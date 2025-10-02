# Manual de Usuario del Firewall de Haiku (Español)

Este manual describe cómo usar la aplicación Firewall de Haiku, incluyendo su interfaz de línea de comandos (CLI) y su interfaz gráfica de usuario (GUI).

## 1. Ejecución de la Aplicación

**Nota sobre la Compilación:** Esta aplicación requiere un entorno de desarrollo de Haiku correctamente configurado para compilar. Si encuentra errores de compilación, asegúrese de que su SDK de Haiku y sus herramientas de construcción estén configurados correctamente.

**Estado Actual del Módulo del Kernel:** El módulo del kernel (`firewall_kmod`) se encuentra actualmente en desarrollo y no compila con éxito debido a problemas no resueltos de inclusión de encabezados. Por lo tanto, las funciones "Activar Módulo" y "Desactivar Módulo" en la GUI no interactuarán con un módulo del kernel funcional, y la lógica de filtrado principal del firewall permanece en el espacio de usuario.

Asumiendo una compilación exitosa de la aplicación de espacio de usuario, puede ejecutarla desde su terminal:

```bash
/boot/home/src/firewall/Haiku/firewall
```

Al ejecutarla por primera vez, se le pedirá que configure un nombre de usuario y una contraseña para la autenticación. Estas credenciales se almacenarán de forma segura en un archivo oculto dentro del directorio de configuración de su usuario.

## 2. Autenticación

Antes de acceder a las funciones del firewall, debe autenticarse. La aplicación le pedirá el nombre de usuario y la contraseña que configuró durante la primera ejecución.

## 3. Interfaz de Línea de Comandos (CLI)

Después de una autenticación exitosa, el firewall presenta un menú principal en la terminal:

```
=======================
Menú del Firewall
=======================
1. Añadir Regla de Firewall
2. Eliminar Regla de Firewall
3. Borrar Todas las Reglas de Firewall
4. Imprimir Reglas de Firewall
5. Contar Reglas de Firewall
6. Buscar Regla de Firewall
7. Bloquear/Permitir Tráfico
8. Salir
=======================
```

### Opciones del Menú:

*   **1. Añadir Regla de Firewall:** Le permite añadir una nueva regla especificando una dirección IP y si se debe permitir o bloquear el tráfico desde ella.
*   **2. Eliminar Regla de Firewall:** Elimina una regla existente basada en la dirección IP.
*   **3. Borrar Todas las Reglas de Firewall:** Elimina todas las reglas de firewall definidas actualmente.
*   **4. Imprimir Reglas de Firewall:** Muestra todas las reglas de firewall activas en la terminal y actualiza la ventana de la GUI.
*   **5. Contar Reglas de Firewall:** Muestra el número total de reglas de firewall activas.
*   **6. Buscar Regla de Firewall:** Busca una regla específica por dirección IP.
*   **7. Bloquear/Permitir Tráfico (Submenú):** Proporciona opciones avanzadas para gestionar el tráfico:
    *   **1. Bloquear Todo el Tráfico:** Bloquea todo el tráfico de red entrante y saliente.
    *   **2. Permitir Todo el Tráfico:** Permite todo el tráfico de red entrante y saliente.
    *   **3. Bloquear Tráfico por Rango de IP:** Bloquea el tráfico de un rango específico de direcciones IP.
    *   **4. Permitir Tráfico por Rango de IP:** Permite el tráfico de un rango específico de direcciones IP.
    *   **5. Bloquear Tráfico por Protocolo:** Bloquea el tráfico para un protocolo específico (por ejemplo, TCP, UDP).
    *   **6. Permitir Tráfico por Protocolo:** Permite el tráfico para un protocolo específico.
    *   **7. Bloquear Tráfico por Puerto:** Bloquea el tráfico en un número de puerto específico.
    *   **8. Permitir Tráfico por Puerto:** Permite el tráfico en un número de puerto específico.
    *   **9. Volver al Menú Principal:** Regresa al menú principal del firewall.
*   **8. Salir:** Sale de la aplicación del firewall.

## 4. Interfaz Gráfica de Usuario (GUI)

Cuando la aplicación se inicia, aparecerá una ventana de Haiku titulada "Haiku Firewall". Esta ventana proporciona una representación visual de las reglas de firewall actualmente activas.

### Elementos de la GUI:

*   **Barra de Menú:**
    *   **Archivo -> Editar Credenciales...:** Abre una ventana para cambiar su nombre de usuario y contraseña.
    *   **Archivo -> Configuración...:** Abre la ventana de Configuración del Firewall.
    *   **Archivo -> Salir:** Sale de la aplicación.
    *   **Ayuda -> Acerca de...:** Muestra información sobre la aplicación.
*   **Pestañas:**
    *   **Reglas:** Muestra una lista de reglas de firewall, indicando el tipo, valor y acción (Permitir/Bloquear) para cada regla. Puede añadir, eliminar y borrar reglas usando los controles debajo de la lista.
    *   **Registro:** Muestra mensajes de registro en tiempo real de la aplicación del firewall.

### Replicante del Deskbar:

Un icono (🛡) aparecerá en su Deskbar de Haiku. Este replicante proporciona acceso rápido a las funciones principales del firewall:

*   **Clic izquierdo:** Alterna la visibilidad de la ventana principal del firewall.
*   **Clic derecho:** Abre un menú contextual con las siguientes opciones:
    *   **Mostrar/Ocultar:** Alterna la visibilidad de la ventana principal del firewall.
    *   **Activar Módulo:** Intenta activar el módulo del kernel del firewall. (Actualmente un marcador de posición, ya que el módulo del kernel no es funcional).
    *   **Desactivar Módulo:** Intenta desactivar el módulo del kernel del firewall. (Actualmente un marcador de posición, ya que el módulo del kernel no es funcional).
    *   **Salir:** Sale de la aplicación del firewall.

    El pequeño círculo en la esquina del icono del Deskbar indica el estado del módulo del kernel:
    *   **Verde:** El módulo se considera activo.
    *   **Rojo:** El módulo se considera inactivo.

### Ventana de Configuración del Firewall:

Accesible desde `Archivo -> Configuración...` en la barra de menú de la ventana principal.

*   **Habilitar Registro Detallado (Depuración):** Una casilla de verificación para alternar la verbosidad del registro de la aplicación. Cuando está habilitado, se mostrarán mensajes de nivel `DEBUG` en la pestaña de Registro y en la consola. Cuando está deshabilitado, solo se mostrarán mensajes de nivel `INFO` y superiores.
*   **Botón Aplicar:** Aplica los cambios realizados en la ventana de configuración.

## 5. Registro y Detección de Anomalías

El firewall se integra con un registrador basado en C++ (`FirewallLogger`) que registra eventos. Estos registros se muestran en la pestaña "Registro" de la GUI y también se imprimen en la consola. La verbosidad del registro se puede controlar a través de la ventana de Configuración.

**Nota:** El script `firewall_logger.py` basado en Python es un componente separado para el análisis de registros fuera de línea y la detección de anomalías. Consulte su documentación para obtener más detalles sobre su uso.
