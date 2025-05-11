Para ejecutar el codigo:

1. terminal1 - Servidor: 
    Crear una nueva variable de entorno: LOG_RPC_IP -> export LOG_RPC_IP=0.0.0.0
    Ejecutar el Servidor -> ./servidor 8082

2. terminal2 - Cliente:
    Ejecutar el cliente -> python3 ./client.py -s 0.0.0.0 -p 8082

3. terminal3 - Servicio Web:
    Ejecutar el Servicio Web -> python3 ./web_service.py

4. terminal4 - Servidor RPC:
    Ejecutar el servidor RCP -> ./servicio_server

5. Se podria crear tantas terminales como se desee para que hagan la función de otro cliete (repetir 2.)

6. Empezar a escribir por la terminal del cliente

