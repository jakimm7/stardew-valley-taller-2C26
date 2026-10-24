## Configuración minima del CMake raíz:
	- Configura el estándar estricto a C++20 y requiere pthreads
	- Agrega flags de compilación estricta (-Wall -Wextra -Wpedantic)
	- Deja preparadas las variables de compilación para Sanitizers (addres, thread, undefined)
	- Comenta los add_subdirectory() para evitar errores de CMake hasta crear los demas dentro de common_src, server_src, client_src 
