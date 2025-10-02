#/bin/bash
set -e
SCRIPT_NAME=$(basename "$0")
SCRIPT_DIR=$(pwd)
PREINSTALL_DEPS=false

print_help() {
	echo "Usage: $SCRIPT_NAME [options]"
	echo "Running without parameters runs the building commands."
	echo "[options] include:"
	echo "--help                  Prints this message and exits."
	echo "--install-dependencies  Runs the building commands after preinstalling build dependencies."
}

for arg in "$@"; do
	if [[ "$arg" == "--install-dependencies" ]]; then
		PREINSTALL_DEPS=true
	elif [[ "$arg" == "--help" ]]; then
		print_help
		exit 0
	else
		echo "Unrecognized parameter: $arg"
	fi
done

if $PREINSTALL_DEPS; then
	echo "Installing compilation dependencies..."
	pkgman install -y ninja meson cmake llvm12 llvm12_libs mesa_devel glslang glslang_devel python3.10 pip_python310 mako_python310 pyyaml_python310
fi

rm -rf install
INSTALL="$PWD/install"

export PKG_CONFIG_PATH="$INSTALL/lib/pkgconfig:$PKG_CONFIG_PATH"
export PATH="$INSTALL/bin:$PATH"

build_package() {
	NAME=$1; shift
	BUILD_DIR="$NAME/build.$(getarch)"
	rm -rf "$BUILD_DIR"
	mkdir "$BUILD_DIR"
	(cd "$BUILD_DIR" ; meson .. -Dprefix="$INSTALL" "$@" ; ninja install)
}

build_package_cmake() {
	NAME=$1; shift
	BUILD_DIR="$NAME/build.$(getarch)"
	rm -rf "$BUILD_DIR"
	mkdir "$BUILD_DIR"
	(cd "$BUILD_DIR" ; cmake .. -DENABLE_OPT=0 -DCMAKE_INSTALL_PREFIX="$INSTALL" -G Ninja "$@" ; ninja install)
}

# Stuff to get things compiled...
PATCHER_CPP="patcher.cpp"
if [[ ! -f "$PATCHER_CPP" ]]; then
	echo "Creating $PATCHER_CPP..."
	cat <<EOF > "$PATCHER_CPP"
#include "patcher.h"

#if !defined(_kern_dup_foreign)
#include <fs/fd.h>
int _kern_dup_foreign(team_id from, team_id to, int fd, int mode)
{
	(void)to; // unused
	(void)mode; // unused
	return dup_foreign_fd(from, fd, true);
}
#endif /* !defined(_kern_dup_foreign) */

EOF
fi
PATCHER_H="patcher.h"
if [[ ! -f "$PATCHER_H" ]]; then
	echo "Creating $PATCHER_H..."
	cat <<EOF > "$PATCHER_H"
#ifndef __PATCHER_H__
#define __PATCHER_H__

#include <OS.h>
#include <SupportDefs.h>

#if !defined(_kern_dup_foreign)
extern int _kern_dup_foreign(team_id teamFrom, team_id teamTo, int filDes, int openMode);
#endif /* !defined(_kern_dup_foreign) */

#endif /* __PATCHER_H__ */

EOF
fi


git clone https://github.com/X547/Locks.git
echo "Patching Locks code..."
patch "Locks/Sem.cpp" <<'EOF'
--- Locks/Sem.cpp
+++ Locks/Sem.cpp
@@ -43,5 +43,6 @@
 	if (oldValue > -1)
 		return;

-	_kern_mutex_sem_release(sem);
+	uint32 semRelFlags = 0;
+	_kern_mutex_sem_release(sem, semRelFlags);
 }
EOF
patch "Locks/Mutex.cpp" <<'EOF'
--- Locks/Mutex.cpp
+++ Locks/Mutex.cpp
@@ -39,7 +39,7 @@
 		(oldValue & B_USER_MUTEX_DISABLED) == 0
 	) {
 		// will set B_USER_MUTEX_LOCKED
-		_kern_mutex_unlock(&fValue, releaseAll ? B_USER_MUTEX_UNBLOCK_ALL : 0);
+		_kern_mutex_unblock(&fValue, releaseAll ? B_USER_MUTEX_UNBLOCK_ALL : 0);
 	}
 }

@@ -59,7 +59,7 @@
 	return Acquire(flags, timeout);
 }
 #endif
-	status_t res = _kern_mutex_switch_lock(&src.fValue, &fValue, NULL /* name */, flags, timeout);
+	status_t res = _kern_mutex_switch_lock(&src.fValue, 0 /*fromFlags*/, &fValue, NULL /* name */, flags, timeout);
 	while (res == B_INTERRUPTED) {
 		res = _kern_mutex_lock(&fValue, NULL /* name */, flags, timeout);
 	}
EOF
git clone https://github.com/X547/SADomains.git
git clone https://github.com/X547/ThreadLink.git
git clone https://github.com/X547/VideoStreams.git
echo "Patching VideoStreams code..."
patch "VideoStreams/VideoBufferUtils.cpp" <<'EOF'
--- VideoStreams/VideoBufferUtils.cpp
+++ VideoStreams/VideoBufferUtils.cpp
@@ -6,6 +6,7 @@
 #include <syscalls.h>
 #include <sys/stat.h>
 #include <stdio.h>
+#include "patcher.h"

 #define CheckRet(err) {status_t _err = (err); if (_err < B_OK) return _err;}

@@ -20,7 +21,7 @@
 		.offset  = (addr_t)bmp.Bits() - (addr_t)info.address,
 		.size    = (uint64)bmp.BitsLength(),
 		.kind    = bufferRefArea,
-		.area    = {.area = {.id = bmp.Area()}}
+		.area    = {.id = bmp.Area()}
 	};
 	buf.format = BufferFormat {
 		.bytesPerRow = bmp.BytesPerRow(),
EOF
patch "VideoStreams/meson.build" <<'EOF'
--- VideoStreams/meson.build
+++ VideoStreams/meson.build
@@ -27,18 +27,28 @@
 	'VideoBufferBindSW.cpp',
 	'VideoBufferBindBitmap.cpp',
 	'ConsumerView.cpp',
+	'../patcher.cpp',
 ]

+dep_kernel = declare_dependency(
+	link_args: ['/boot/system/develop/lib/_KERNEL_']
+)
+
 VideoStreamsLib = shared_library(
 	'videostreams',
 	sources,
 	include_directories: [
+		'..',
 		'/boot/system/develop/headers/private/app',
+		'/boot/system/develop/headers/private/kernel',
+		'/boot/system/develop/headers/private/kernel/arch/x86',
+		'/boot/system/develop/headers/private/kernel/boot/platform/efi',
 		'/boot/system/develop/headers/private/shared',
 		'/boot/system/develop/headers/private/system',
 		'/boot/system/develop/headers/private/system/arch/x86_64', # !!!
 	],
 	dependencies: [
+		dep_kernel,
 		compiler.find_library('be')
 	],
 	gnu_symbol_visibility: 'hidden',
@@ -50,6 +60,8 @@
 	include_directories: [
 		'.',
 		'/boot/system/develop/headers/private/app',
+		'/boot/system/develop/headers/private/kernel',
+		'/boot/system/develop/headers/private/kernel/arch/x86',
 		'/boot/system/develop/headers/private/shared',
 	]
 )
EOF
git clone https://github.com/X547/RadeonGfx.git
echo "Patching RadeonGfx code..."
patch "RadeonGfx/radeon_gfx.accelerant/RadeonGfxAccelerant.h" <<'EOF'
--- RadeonGfx/radeon_gfx.accelerant/RadeonGfxAccelerant.h
+++ RadeonGfx/radeon_gfx.accelerant/RadeonGfxAccelerant.h
@@ -27,14 +27,14 @@

 	int DrmVersion(struct drm_version *version) final;

-	int DrmCloseBufferHandle(uint32_t handle) final;
-	int DrmPrimeHandleToFD(uint32_t handle, uint32_t flags, int *prime_fd) final;
-	int DrmPrimeFDToHandle(int prime_fd, uint32_t *handle) final;
+	int DrmBoClose(uint32_t handle) final;
+	int DrmBoExportFd(uint32_t handle, uint32_t flags, int *prime_fd) final;
+	int DrmBoImportFd(int prime_fd, uint32_t *handle) final;

 	int DrmSyncobjCreate(uint32_t flags, uint32_t *handle) final;
 	int DrmSyncobjDestroy(uint32_t handle) final;
-	int DrmSyncobjHandleToFD(uint32_t handle, int *obj_fd) final;
-	int DrmSyncobjFDToHandle(int obj_fd, uint32_t *handle) final;
+	int DrmSyncobjExportFd(uint32_t handle, int *obj_fd) final;
+	int DrmSyncobjImportFd(int obj_fd, uint32_t *handle) final;
 	int DrmSyncobjImportSyncFile(uint32_t handle, int sync_file_fd) final;
 	int DrmSyncobjExportSyncFile(uint32_t handle, int *sync_file_fd) final;
 	int DrmSyncobjWait(uint32_t *handles, unsigned num_handles, int64_t timeout_nsec, unsigned flags, uint32_t *first_signaled) final;
@@ -54,7 +54,7 @@
 	int AmdgpuBoSetMetadata(uint32_t bo, struct amdgpu_bo_metadata *info);
 	int AmdgpuBoVaOpRaw(uint32_t bo, uint64_t offset, uint64_t size, uint64_t addr, uint64_t flags, uint32_t ops);
 	int AmdgpuBoCpuMap(uint32_t bo, void **cpu);
-	int AmdgpuCsSubmitRaw(uint32_t context_id, uint32_t bo_list_handle, int num_chunks, struct drm_amdgpu_cs_chunk *chunks, uint64_t *seq_no);
+	int AmdgpuCsSubmitRaw(uint32_t context_id, uint32_t bo_list_handle, uint32_t num_chunks, struct drm_amdgpu_cs_chunk *chunks, uint64_t *seq_no);
 	int AmdgpuWaitCs(uint32_t ctx_id, unsigned ip, unsigned ip_instance, uint32_t ring, uint64_t handle, uint64_t timeout_ns, bool *busy);
 	int AmdgpuCtxRaw(union drm_amdgpu_ctx *args);
EOF
patch "RadeonGfx/radeon_gfx.accelerant/RadeonGfxAccelerant.cpp" <<'EOF'
--- RadeonGfx/radeon_gfx.accelerant/RadeonGfxAccelerant.cpp
+++ RadeonGfx/radeon_gfx.accelerant/RadeonGfxAccelerant.cpp
@@ -116,7 +116,7 @@
 }


-int RadeonGfxAccelerant::DrmCloseBufferHandle(uint32_t handle)
+int RadeonGfxAccelerant::DrmBoClose(uint32_t handle)
 {
 	ThreadLinkHolder link(fConn);
 	link.StartMessage(radeonIoctlMsg);
@@ -130,7 +130,7 @@
 	return B_OK;
 }

-int RadeonGfxAccelerant::DrmPrimeHandleToFD(uint32_t handle, uint32_t flags, int *prime_fd)
+int RadeonGfxAccelerant::DrmBoExportFd(uint32_t handle, uint32_t flags, int *prime_fd)
 {
 	(void)flags;
 	ThreadLinkHolder link(fConn);
@@ -145,7 +145,7 @@
 	return B_OK;
 }

-int RadeonGfxAccelerant::DrmPrimeFDToHandle(int prime_fd, uint32_t *handle)
+int RadeonGfxAccelerant::DrmBoImportFd(int prime_fd, uint32_t *handle)
 {
 	ThreadLinkHolder link(fConn);
 	link.StartMessage(radeonIoctlMsg);
@@ -188,7 +188,7 @@
 	return B_OK;
 }

-int RadeonGfxAccelerant::DrmSyncobjHandleToFD(uint32_t handle, int *obj_fd)
+int RadeonGfxAccelerant::DrmSyncobjExportFd(uint32_t handle, int *obj_fd)
 {
 	ThreadLinkHolder link(fConn);
 	link.StartMessage(radeonIoctlMsg);
@@ -202,7 +202,7 @@
 	return B_OK;
 }

-int RadeonGfxAccelerant::DrmSyncobjFDToHandle(int obj_fd, uint32_t *handle)
+int RadeonGfxAccelerant::DrmSyncobjImportFd(int obj_fd, uint32_t *handle)
 {
 	ThreadLinkHolder link(fConn);
 	link.StartMessage(radeonIoctlMsg);
@@ -543,7 +543,7 @@
 	return B_OK;
 }

-int RadeonGfxAccelerant::AmdgpuCsSubmitRaw(uint32_t context_id, uint32_t bo_list_handle, int num_chunks, struct drm_amdgpu_cs_chunk *chunks, uint64_t *seq_no)
+int RadeonGfxAccelerant::AmdgpuCsSubmitRaw(uint32_t context_id, uint32_t bo_list_handle, uint32_t num_chunks, struct drm_amdgpu_cs_chunk *chunks, uint64_t *seq_no)
 {
 	ThreadLinkHolder link(fConn);
 	link.StartMessage(radeonIoctlMsg);
EOF
patch "RadeonGfx/display/DisplayConsumer.cpp" <<'EOF'
--- RadeonGfx/display/DisplayConsumer.cpp
+++ RadeonGfx/display/DisplayConsumer.cpp
@@ -9,6 +9,7 @@
 #include "dce_6_0_d.h"
 #include <stdio.h>
 #include <syscalls.h>
+#include "patcher.h"

 #define RADEON_TILING_MACRO				0x1
 #define RADEON_TILING_MICRO				0x2
EOF
patch "RadeonGfx/drm/DrmInterface.cpp" <<'EOF'
--- RadeonGfx/drm/DrmInterface.cpp
+++ RadeonGfx/drm/DrmInterface.cpp
@@ -16,6 +16,7 @@
 #include <stdio.h>
 #include <string.h>
 #include <syscalls.h>
+#include "patcher.h"


 ExternalPtr<TeamState> gTeamState;
EOF
patch "RadeonGfx/kernel/radeon_gfx/driver.cpp" <<'EOF'
--- RadeonGfx/kernel/radeon_gfx/driver.cpp
+++ RadeonGfx/kernel/radeon_gfx/driver.cpp
@@ -661,7 +661,6 @@ int32 api_version = B_CUR_DRIVER_API_VERSION;
 char* gDeviceNames[MAX_CARDS + 1];
 radeon_info* gDeviceInfo[MAX_CARDS];
 pci_module_info* gPCI;
-pci_x86_module_info* gPCIx86Module = NULL;
 mutex gLock;


@@ -736,13 +735,6 @@ init_driver(void)

 	mutex_init(&gLock, "radeon hd ksync");

-	// Try to get the PCI x86 module as well so we can enable possible MSIs.
-	if (get_module(B_PCI_X86_MODULE_NAME,
-			(module_info **)&gPCIx86Module) != B_OK) {
-		ERROR("failed to get pci x86 module\n");
-		gPCIx86Module = NULL;
-	}
-
 	// find devices

 	int32 found = 0;
@@ -802,10 +794,6 @@ init_driver(void)
 		mutex_destroy(&gLock);
 		put_module(B_AGP_GART_MODULE_NAME);
 		put_module(B_PCI_MODULE_NAME);
-		if (gPCIx86Module != NULL) {
-			gPCIx86Module = NULL;
-			put_module(B_PCI_X86_MODULE_NAME);
-		}
 		ERROR("%s: no supported devices found\n", __func__);
 		return ENODEV;
 	}
@@ -829,10 +817,6 @@ uninit_driver(void)
 	}

 	put_module(B_PCI_MODULE_NAME);
-	if (gPCIx86Module != NULL) {
-		gPCIx86Module = NULL;
-		put_module(B_PCI_X86_MODULE_NAME);
-	}
 }


EOF
patch "RadeonGfx/kernel/radeon_gfx/driver.h" <<'EOF'
--- RadeonGfx/kernel/radeon_gfx/driver.h
+++ RadeonGfx/kernel/radeon_gfx/driver.h
@@ -33,7 +33,6 @@
 extern char* gDeviceNames[];
 extern radeon_info* gDeviceInfo[];
 extern pci_module_info* gPCI;
-extern pci_x86_module_info* gPCIx86Module;
 extern mutex gLock;


EOF
patch "RadeonGfx/kernel/radeon_gfx/radeon_hd.cpp" <<'EOF'
--- RadeonGfx/kernel/radeon_gfx/radeon_hd.cpp
+++ RadeonGfx/kernel/radeon_gfx/radeon_hd.cpp
@@ -716,12 +716,12 @@ init_interrupt_handler(radeon_info &info)
 	info.use_msi = false;
 	if (info.pci->u.h0.interrupt_pin != 0x00)
 		info.irq = info.pci->u.h0.interrupt_line;
-	if (gPCIx86Module != NULL && gPCIx86Module->get_msi_count(info.pci->bus,
+	if (gPCI->get_msi_count(info.pci->bus,
 			info.pci->device, info.pci->function) >= 1) {
 		uint8 msiVector = 0;
-		if (gPCIx86Module->configure_msi(info.pci->bus, info.pci->device,
-				info.pci->function, 1, &msiVector) == B_OK
-			&& gPCIx86Module->enable_msi(info.pci->bus, info.pci->device,
+		if (gPCI->configure_msi(info.pci->bus, info.pci->device,
+				info.pci->function, 1, (uint32*)&msiVector) == B_OK
+			&& gPCI->enable_msi(info.pci->bus, info.pci->device,
 				info.pci->function) == B_OK) {
 			TRACE("using message signaled interrupts\n");
 			info.irq = msiVector;
@@ -987,10 +987,10 @@ radeon_hd_uninit(radeon_info &info)
 	if (info.shared_info->vblank_sem > 0) {
 		remove_io_interrupt_handler(info.irq, radeon_hd_interrupt_handler, &info);

-		if (info.use_msi && gPCIx86Module != NULL) {
-			gPCIx86Module->disable_msi(info.pci->bus,
+		if (info.use_msi && gPCI != NULL) {
+			gPCI->disable_msi(info.pci->bus,
 				info.pci->device, info.pci->function);
-			gPCIx86Module->unconfigure_msi(info.pci->bus,
+			gPCI->unconfigure_msi(info.pci->bus,
 				info.pci->device, info.pci->function);
 		}
 	}
EOF
patch "RadeonGfx/kernel/radeon_gfx/radeon_hd_private.h" <<'EOF'
--- RadeonGfx/kernel/radeon_gfx/radeon_hd_private.h
+++ RadeonGfx/kernel/radeon_gfx/radeon_hd_private.h
@@ -13,7 +13,6 @@
 #include <AGP.h>
 #include <KernelExport.h>
 #include <PCI.h>
-#include <PCI_x86.h>

 #include "radeon_gfx.h"
 #include "lock.h"
EOF
patch "RadeonGfx/meson.build" <<'EOF'
--- RadeonGfx/meson.build
+++ RadeonGfx/meson.build
@@ -9,7 +9,9 @@
 add_project_arguments('-Wno-pedantic', language: 'cpp')
 add_project_arguments('-Wno-missing-field-initializers', language: 'cpp')

-
+dep_kernel = declare_dependency(
+	link_args: ['/boot/system/develop/lib/_KERNEL_']
+)
 dep_libbe = compiler.find_library('be')
 dep_libgame = compiler.find_library('game')
 dep_libaccelerant = dependency('libaccelerant')
@@ -66,19 +68,25 @@
 		'Units/InstantiateUnits.cpp',
 		'Units/DmaV1Unit.cpp',
 		'Units/GfxV6Unit.cpp',
+		'../patcher.cpp',
 	],
 	include_directories: [
+		'..',
 		'headers',
 		'drm',
 		'atombios',
 		'display',
 		'kernel/radeon_gfx/headers/radeon_gfx',
+		'/boot/system/develop/headers/private/kernel',
+		'/boot/system/develop/headers/private/kernel/arch/x86',
+		'/boot/system/develop/headers/private/kernel/boot/platform/efi',
 		'/boot/system/develop/headers/private/shared',
 		'/boot/system/develop/headers/private/graphics/common',
 		'/boot/system/develop/headers/private/system',
 		'/boot/system/develop/headers/private/system/arch/x86_64',
 	],
 	dependencies: [
+		dep_kernel,
 		dep_libsync,
 		dep_libbe,
 		dep_libgame,
EOF
git clone --depth 1 https://github.com/X547/mesa-drm.git libdrm
git clone https://github.com/X547/libdrm2.git
echo "Patching libdrm2 code..."
patch "libdrm2/amdgpu/amdgpu_cs.c" <<'EOF'
--- libdrm2/amdgpu/amdgpu_cs.c
+++ libdrm2/amdgpu/amdgpu_cs.c
@@ -675,7 +675,7 @@
 	if (NULL == dev)
 		return EINVAL;

-	return dev->acc_drm->vt->DrmSyncobjHandleToFD(dev->acc_drm, handle, shared_fd);
+	return dev->acc_drm->vt->DrmSyncobjExportFd(dev->acc_drm, handle, shared_fd);
 }

 drm_public int amdgpu_cs_import_syncobj(amdgpu_device_handle dev,
@@ -685,7 +685,7 @@
 	if (NULL == dev)
 		return EINVAL;

-	return dev->acc_drm->vt->DrmSyncobjFDToHandle(dev->acc_drm, shared_fd, handle);
+	return dev->acc_drm->vt->DrmSyncobjImportFd(dev->acc_drm, shared_fd, handle);
 }

 drm_public int amdgpu_cs_syncobj_export_sync_file(amdgpu_device_handle dev,
EOF
patch "libdrm2/amdgpu/amdgpu_bo.c" <<'EOF'
--- libdrm2/amdgpu/amdgpu_bo.c
+++ libdrm2/amdgpu/amdgpu_bo.c
@@ -86,7 +86,7 @@
 	r = amdgpu_bo_create(dev, alloc_buffer->alloc_size, handle, buf_handle);
 	pthread_mutex_unlock(&dev->bo_table_mutex);
 	if (r) {
-		dev->acc_drm->vt->DrmCloseBufferHandle(dev->acc_drm, handle);
+		dev->acc_drm->vt->DrmBoClose(dev->acc_drm, handle);
 	}

 out:
@@ -131,7 +131,7 @@
 		return 0;

 	case amdgpu_bo_handle_type_dma_buf_fd:
-		return bo->dev->acc_drm->vt->DrmPrimeHandleToFD(bo->dev->acc_drm, bo->handle, DRM_CLOEXEC | DRM_RDWR, (int*)shared_handle);
+		return bo->dev->acc_drm->vt->DrmBoExportFd(bo->dev->acc_drm, bo->handle, DRM_CLOEXEC | DRM_RDWR, (int*)shared_handle);
 	}
 	return EINVAL;
 }
@@ -156,7 +156,7 @@
 	if (type == amdgpu_bo_handle_type_dma_buf_fd) {

 		/* Get a KMS handle. */
-		r = dev->acc_drm->vt->DrmPrimeFDToHandle(dev->acc_drm, shared_handle, &handle);
+		r = dev->acc_drm->vt->DrmBoImportFd(dev->acc_drm, shared_handle, &handle);
 		if (r)
 			goto unlock;

@@ -240,7 +240,7 @@
 	if (bo)
 		amdgpu_bo_free(bo);
 	else
-		dev->acc_drm->vt->DrmCloseBufferHandle(dev->acc_drm, handle);
+		dev->acc_drm->vt->DrmBoClose(dev->acc_drm, handle);
 unlock:
 	pthread_mutex_unlock(&dev->bo_table_mutex);
 	return r;
@@ -269,7 +269,7 @@
 			amdgpu_bo_cpu_unmap(bo);
 		}

-		dev->acc_drm->vt->DrmCloseBufferHandle(dev->acc_drm, bo->handle);
+		dev->acc_drm->vt->DrmBoClose(dev->acc_drm, bo->handle);
 		pthread_mutex_destroy(&bo->cpu_access_mutex);
 		free(bo);
 	}
@@ -420,7 +420,7 @@
 	r = amdgpu_bo_create(dev, size, handle, buf_handle);
 	pthread_mutex_unlock(&dev->bo_table_mutex);
 	if (r) {
-		dev->acc_drm->vt->DrmCloseBufferHandle(dev->acc_drm, handle);
+		dev->acc_drm->vt->DrmBoClose(dev->acc_drm, handle);
 	}

 out:
EOF
patch "libdrm2/amdgpu/amdgpu_device.c" <<'EOF'
--- libdrm2/amdgpu/amdgpu_device.c
+++ libdrm2/amdgpu/amdgpu_device.c
@@ -134,13 +134,13 @@

 	acc->vt->AcquireReference(acc);
 	dev->acc_base = acc;
-	dev->acc_drm = (accelerant_drm*)dev->acc_base->vt->QueryInterface(dev->acc_base, B_ACCELERANT_IFACE_DRM);
+	dev->acc_drm = (accelerant_drm*)dev->acc_base->vt->QueryInterface(dev->acc_base, B_ACCELERANT_IFACE_DRM, 0);
 	if (!dev->acc_drm) {
 		fprintf(stderr, "%s: Accelerant don't provide DRM interface\n", __func__);
 		r = EBADF;
 		goto cleanup;
 	}
-	dev->acc_amdgpu = (accelerant_amdgpu*)dev->acc_base->vt->QueryInterface(dev->acc_base, B_ACCELERANT_IFACE_AMDGPU);
+	dev->acc_amdgpu = (accelerant_amdgpu*)dev->acc_base->vt->QueryInterface(dev->acc_base, B_ACCELERANT_IFACE_AMDGPU, 0);
 	if (!dev->acc_amdgpu) {
 		fprintf(stderr, "%s: Accelerant don't provide AMDGPU interface\n", __func__);
 		r = EBADF;
EOF
git clone https://github.com/X547/libglvnd.git
git clone --depth 1 https://github.com/KhronosGroup/glslang.git
git clone --depth 1 -b main https://github.com/X547/mesa.git
TEMP_DIR2=$(pwd)
cd mesa
git fetch --depth 1 origin 828c3cf002ba4901ef65cd0665149d14c30df1d8
git checkout 828c3cf002ba4901ef65cd0665149d14c30df1d8
cd $TEMP_DIR2
git clone https://github.com/X547/VideoStreamsWsi.git
git clone https://github.com/X547/accelerant2.git

mkdir -p SADomains/subprojects
ln -sfT "../../Locks" SADomains/subprojects/Locks

mkdir -p RadeonGfx/subprojects
ln -sfT "../../Locks" RadeonGfx/subprojects/Locks
ln -sfT "../../SADomains" RadeonGfx/subprojects/SADomains
ln -sfT "../../ThreadLink" RadeonGfx/subprojects/ThreadLink

mkdir -p libdrm2/subprojects
ln -sfT "../../Locks" libdrm2/subprojects/Locks
ln -sfT "../../ThreadLink" libdrm2/subprojects/ThreadLink
# The following symlink is created to prevent "missing header" error
ln -sfT "../../libdrm2/headers" libdrm2/headers/libdrm

# Another symlink to prevent "missing header" error in VideoStreams
TEMP_DIR=$(pwd)
cd $SCRIPT_DIR/VideoStreams
ln -sf "../RadeonGfx/kernel/radeon_gfx/kernel_debug_config.h"
cd $SCRIPT_DIR/RadeonGfx
ln -sf "./kernel/radeon_gfx/kernel_debug_config.h"
cd $SCRIPT_DIR/glslang
python3 ./update_glslang_sources.py
cd $TEMP_DIR

build_package accelerant2

build_package libdrm -Dintel=false
build_package libdrm2

build_package VideoStreams

build_package RadeonGfx
(cd RadeonGfx/kernel/radeon_gfx ; make)

build_package libglvnd -Dx11=disabled -Dhgl=true
build_package_cmake glslang
build_package mesa -Degl=true -Dglvnd=true

build_package VideoStreamsWsi
