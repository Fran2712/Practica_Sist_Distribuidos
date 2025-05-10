# python3 client.py -s 0.0.0.0 -p 8082
from enum import Enum
import socket
import threading
import struct
import argparse
import os
import requests

def readString(sock, length):
    buffer = b''
    while len(buffer) < length:
        chunk = sock.recv(length - len(buffer))
        if not chunk:
            raise ConnectionError("Conexión cerrada mientras se recibía la cadena.")
        buffer += chunk

    return buffer.decode('utf-8')  # Ajusta el encoding si es necesario

def readint(sock):
    data = sock.recv(4)  # Recibir 4 bytes
    if len(data) < 4:
        raise ConnectionError("No se recibieron suficientes bytes para un int32")

    valor = struct.unpack('!i', data)[0]  # '!i' = big-endian int32
    return(valor) 


def recv_all(sock, length):
    data = b''
    while len(data) < length:
        more = sock.recv(length - len(data))
        if not more:
            raise EOFError("Conexión cerrada antes de recibir todos los datos")
        data += more
    return data


class client :



    # ******************** TYPES *********************

    # *

    # * @brief Return codes for the protocol methods

    class RC(Enum) :

        OK = 0

        ERROR = 1

        USER_ERROR = 2



    # ****************** ATTRIBUTES ******************

    _server = None

    _port = -1
    
    _user_connected = "" # Para almacenar el usuario conectado
    
    _server_thread = None # Para almacenar el hilo creado en connect
    _server_socket = None # Para almacenar el socket creado en connect
    _stop_event = threading.Event()
    _user_list = {} # Para almacenar los usuarios conectados
    _deleted_files = [] # Para almacenar los ficheros borrados


    # ******************** METHODS *******************





    @staticmethod

    def  register(user) :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('REGISTER').to_bytes(4, byteorder='big'))
            sock.sendall(b'REGISTER')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # Envia el nombre de usuario
            sock.sendall(len(user).to_bytes(4, byteorder='big'))
            sock.sendall(user.encode())
            
            
            
            message = ''
            while True:
                msg = sock.recv(1)
                response_code = msg[0]
                break
            
            if response_code == 0:
                print("c> REGISTER OK")
                client._user_connected = user # Guardamos el usuario conectado
            elif response_code == 1:
                print("c> USERNAME IN USE")
            else:
                print("c> FAIL")
                
        finally:
            sock.close()

        return client.RC.ERROR



   

    @staticmethod

    def  unregister(user) :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('UNREGISTER').to_bytes(4, byteorder='big'))
            sock.sendall(b'UNREGISTER')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # Envia el nombre de usuario
            sock.sendall(len(user).to_bytes(4, byteorder='big'))
            sock.sendall(user.encode())
            
            message = ''
            while True:
                msg = sock.recv(1)
                response_code = msg[0]
                break
            
            if response_code == 0:
                print("c> UNREGISTER OK")
            elif response_code == 1:
                print("c> USER DOES NOT EXIST")
            else:
                print("c> UNREGISTER")
                
        finally:
            sock.close()

        return client.RC.ERROR


    @staticmethod
    def  connect(user) :
        # Crea el socket en un puerto libre
        client._server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        client._server_socket.bind(('', 0))  # Puerto 0 => el sistema escoge un puerto libre ??
        
        # Recogemos ip y puerto del socket
        ip, puerto = client._server_socket.getsockname()
        
        
        
        # Envia los mensajes al servidor
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('CONNECT').to_bytes(4, byteorder='big'))
            sock.sendall(b'CONNECT')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            # Envia el nombre de usuario
            sock.sendall(len(user).to_bytes(4, byteorder='big'))
            sock.sendall(user.encode())
            # Envia el puerto local de escucha
            sock.sendall(puerto.to_bytes(4, byteorder='big'))
            message = ''
            while True:
                msg = sock.recv(1)
                response_code = msg[0]
                break
            
            if response_code == 0:
                print("c> CONNECT OK")
                #print(f"[INFO] Puerto local libre seleccionado: {puerto}. Esperando conexiones...")
                client._server_socket.listen(1)
                client._server_thread = threading.Thread(target=client.worker, args=(client._server_socket,), daemon=True)
                client._server_thread.start()
                client._user_connected = user # Guardamos el usuario conectado
            elif response_code == 1:
                print("c> CONNECT FAIL, USER DOES NOT EXIST")
            elif response_code == 2:
                print("c> USER ALREADY CONNECTED")
            else:
                print("c> CONNECT FAIL")
                
        finally:
            sock.close()

        
    
        return client.RC.ERROR

    @staticmethod

    def  disconnect(user) :
        #  Write your code here
        # Cierra el socket y el hilo creado en connect 
        
        
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('DISCONNECT').to_bytes(4, byteorder='big'))
            sock.sendall(b'DISCONNECT')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # envia el nombre de usuario
            sock.sendall(len(user).to_bytes(4, byteorder='big'))
            sock.sendall(user.encode())
            
            message = ''
            while True:
                msg = sock.recv(1)
                response_code = msg[0]
                break
            
            if response_code == 0:
                print("c> DISCONNECT OK")
                try:
                    client._server_socket.close()
                    client._stop_event.set()
                    client._server_thread.join()
                    client._user_connected = "" # Limpiamos el usuario conectado
                except Exception as e:
                    pass
            elif response_code == 1:
                print("c> DISCONNECT FAIL, USER DOES NOT EXIST")
            elif response_code == 2:
                print("c> DISCONNECT FAIL, USER NOT CONNECTED")
            else:
                print("c> DISCONNECT FAIL")
                
        finally:
            sock.close()
        
        
        
        return client.RC.ERROR

    @staticmethod

    def  publish(fileName,  description) :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('PUBLISH').to_bytes(4, byteorder='big'))
            sock.sendall(b'PUBLISH')

            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # Envia el nombre de usuario
            sock.sendall(len(client._user_connected).to_bytes(4, byteorder='big'))
            sock.sendall(client._user_connected.encode())
            # Envia el nombre del fichero
            sock.sendall(len(fileName).to_bytes(4, byteorder='big'))
            sock.sendall(fileName.encode())
            
            # Envia la descripcion
            sock.sendall(len(description).to_bytes(4, byteorder='big'))
            # description = description.replace(':', '') # Evitar problemas en el servidor
            sock.sendall(description.encode())
            
            
            message = ''
            while True:
                msg = sock.recv(1)
                response_code = msg[0]
                break
            
            if response_code == 0:
                print("c> PUBLISH OK")
                if fileName in client._deleted_files:
                    client._deleted_files.remove(fileName)
            elif response_code == 1:
                print("c> PUBLISH FAIL, USER DOES NOT EXIST")
            elif response_code == 2:
                print("c> PUBLISH FAIL, USER NOT CONNECTED")
            elif response_code == 3:
                print("c> PUBLISH FAIL, CONTENT ALREADY PUBLISHED")
            else:
                print("c> PUBLISH FAIL")
                
        finally:
            sock.close()
        return client.RC.ERROR

    @staticmethod

    def  delete(fileName) :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('DELETE').to_bytes(4, byteorder='big'))
            sock.sendall(b'DELETE')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # Envia el nombre de usuario
            sock.sendall(len(client._user_connected).to_bytes(4, byteorder='big'))
            sock.sendall(client._user_connected.encode())
            # Envia el nombre del fichero
            sock.sendall(len(fileName).to_bytes(4, byteorder='big'))
            sock.sendall(fileName.encode())
            
            message = ''
            while True:
                msg = sock.recv(1)
                response_code = msg[0]
                break
            
            if response_code == 0:
                print("c> DELETE OK")
                client._deleted_files.append(fileName) # Guardamos el fichero borrado
            elif response_code == 1:
                print("c> DELETE FAIL, USER DOES NOT EXIST")
            elif response_code == 2:
                print("c> DELETE FAIL, USER NOT CONNECTED")
            elif response_code == 3:
                print("c> DELETE FAIL, CONTENT NOT PUBLISHED")
            else:
                print("c> DELETE FAIL")
                
        finally:
            sock.close()

        return client.RC.ERROR

    @staticmethod

    def  listusers() :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('LIST_USERS').to_bytes(4, byteorder='big'))
            sock.sendall(b'LIST_USERS')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # Envia el nombre de usuario
            sock.sendall(len(client._user_connected).to_bytes(4, byteorder='big'))
            sock.sendall(client._user_connected.encode())
            
            message = ''
            ctlr = True
            while ctlr:
                msg = sock.recv(1)
                response_code = msg[0]
                ctlr = False
            
            if response_code == 0:
                print("c> LIST_USERS OK")
                client._user_list.clear() # Limpiamos la lista de usuarios

                num_users = readint(sock) # Recibimos el numero de usuarios
                for i in range(num_users):
                    length_username = readint(sock) # Recibimos el tamaño del nombre de usuario
                    username = readString(sock,length_username) # Recibimos el nombre de usuario
                    port = readint(sock) # Recibimos el puerto
                    length_ip = readint(sock) # Recibimos el tamaño de la IP
                    ip = readString(sock,length_ip) # Recibimos la IP
                    client._user_list[username] = (ip, port) # Guardamos el usuario y su IP y puerto
                    print(f"{username} {ip} {port}")
                
            elif response_code == 1:
                print("c> LIST_USERS FAIL, USER DOES NOT EXIST")
            elif response_code == 2:
                print("c> LIST_USERS FAIL, USER NOT CONNECTED")
            else:
                print("c> LIST_USERS FAIL")
                
        finally:
            sock.close()

        return client.RC.ERROR

    @staticmethod

    def  listcontent(user) :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_address = (client._server, client._port)
        #print('connecting to {} port {}'.format(*server_address))
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('LIST_CONTENT').to_bytes(4, byteorder='big'))
            sock.sendall(b'LIST_CONTENT')
            
            # Request al servicio web para obtner la fecha y hora actual
            r = requests.post(url="http://127.0.0.1:5000/time",
                  headers={ 'Content-type': 'application/json' })
            
            if r.status_code != 200:
                #print("Error al obtener la fecha y hora actual")
                sock.sendall(r.status_code.to_bytes(4, byteorder='big'))
                return client.RC.ERROR
            
            datetime = r.json()['current_time'] # Obtenemos la fecha y hora actual
            sock.sendall(len(datetime).to_bytes(4, byteorder='big'))
            sock.sendall(datetime.encode())
            
            
            # Envia el nombre de usuario
            sock.sendall(len(client._user_connected).to_bytes(4, byteorder='big'))
            sock.sendall(client._user_connected.encode())
            # Envia el nombre de usuario
            sock.sendall(len(user).to_bytes(4, byteorder='big'))
            sock.sendall(user.encode())
            
            message = ''
            ctlr = True
            while ctlr:
                msg = sock.recv(1)
                response_code = msg[0]
                ctlr = False
            
            if response_code == 0:
                print("c> LIST_CONTENT OK")
                num_files = readint(sock) # Recibimos el numero de usuarios
                for i in range(num_files):
                    length_file = readint(sock) # Recibimos el tamaño del nombre de usuario
                    filename = readString(sock,length_file) # Recibimos el nombre de usuario
                    print(f"    {filename}")
                
            elif response_code == 1:
                print("c> LIST_CONTENT FAIL, USER DOES NOT EXIST")
            elif response_code == 2:
                print("c> LIST_CONTENT FAIL, USER NOT CONNECTED")
            elif response_code == 3:
                print("c> LIST_CONTENT FAIL, REMOTE USER DOES NOT EXIST")
            else:
                print("c> LIST_CONTENT FAIL")
                
        finally:
            sock.close()



        return client.RC.ERROR

    @staticmethod
    def  getfile(user,  remote_FileName,  local_FileName) :
        #  Write your code here
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        ip,port = client._user_list[user] # Obtenemos el puerto y la ip del usuario
        server_address = (ip, port)
        sock.connect(server_address)
        try:
            # Envia OPERACION
            sock.sendall(len('GET_FILE').to_bytes(4, byteorder='big'))
            sock.sendall(b'GET_FILE')
            # Envia el nombre del fichero que quiere descargar
            sock.sendall(len(remote_FileName).to_bytes(4, byteorder='big'))
            sock.sendall(remote_FileName.encode())
            # Recibe el codigo de respuesta
            message = ''
            ctlr = True
            while ctlr:
                msg = sock.recv(4)
                response_code = int.from_bytes(msg, byteorder='big')
                ctlr = False
            
            if response_code == 0:
                print("c> GET_FILE OK")
                # Guarda el fichero recibiendo las peticiones
                file_size = readint(sock) # Recibimos el tamaño del fichero
                with open(local_FileName, 'wb') as f:
                    bytes_received = 0
                    while bytes_received < file_size:
                        chunk = sock.recv(1024)
                        f.write(chunk)
                        bytes_received += len(chunk)
                        
                        
            elif response_code == 1:
                print("c> GET_FILE FAIL, FILE NOT EXIST")
            else:
                print("c> GET_FILE FAIL")
        finally:
            sock.close()
        return client.RC.ERROR

    @staticmethod
    def worker(sock):
        try:
            sock.settimeout(1.0)
            while not client._stop_event.is_set():
                try:
                    conn, addr = sock.accept()
                    try:
                        len_code = readint(conn) # Recibimos el tamaño del codigo de la operacion
                        operation = readString(conn,len_code) # Recibimos el codigo de la operacion
                        # Recibimos el nombre del fichero
                        len_code = readint(conn)
                        filename = readString(conn,len_code)
                        if operation == "GET_FILE":
                            try:
                                with open(filename, 'rb') as f:
                                    if  filename in client._deleted_files:
                                        raise FileNotFoundError
                                    res = 0
                                    conn.sendall(res.to_bytes(4, byteorder='big'))
                                    
                                    filesize = os.path.getsize(filename)
                                    conn.sendall(filesize.to_bytes(4, byteorder='big'))
                                    while True:
                                        chunk = f.read(1024)
                                        if not chunk:
                                            break
                                        conn.sendall(chunk)
                                        
                                        
                            except FileNotFoundError:
                                # enviar 1
                                res = 1
                                conn.sendall(res.to_bytes(4, byteorder='big'))
                                
                    except Exception as e:
                        res = 2
                        conn.sendall(res.to_bytes(4, byteorder='big'))
                        
                    #data = conn.recv(1024)  # Adjust buffer size as needed
                    # Process the received data here
                    #print(f"Received: {data.decode()}")
                       
                except socket.timeout:
                    continue  # No pasa nada, vuelve a chequear el stop_event
                except Exception as e:
                    continue
        finally:
            # Clean up the connection
            sock.close()


    # *

    # **

    # * @brief Command interpreter for the client. It calls the protocol functions.

    @staticmethod

    def shell():



        while (True) :

            try :

                command = input("c> ")

                line = command.split(" ")

                if (len(line) > 0):



                    line[0] = line[0].upper()



                    if (line[0]=="REGISTER") :

                        if (len(line) == 2) :

                            client.register(line[1])

                        else :

                            print("Syntax error. Usage: REGISTER <userName>")



                    elif(line[0]=="UNREGISTER") :

                        if (len(line) == 2) :

                            client.unregister(line[1])

                        else :

                            print("Syntax error. Usage: UNREGISTER <userName>")



                    elif(line[0]=="CONNECT") :

                        if (len(line) == 2) :

                            client.connect(line[1])

                        else :

                            print("Syntax error. Usage: CONNECT <userName>")

                    

                    elif(line[0]=="PUBLISH") :

                        if (len(line) >= 3) :

                            #  Remove first two words

                            description = ' '.join(line[2:])

                            client.publish(line[1], description)

                        else :

                            print("Syntax error. Usage: PUBLISH <fileName> <description>")



                    elif(line[0]=="DELETE") :

                        if (len(line) == 2) :

                            client.delete(line[1])

                        else :

                            print("Syntax error. Usage: DELETE <fileName>")



                    elif(line[0]=="LIST_USERS") :

                        if (len(line) == 1) :

                            client.listusers()

                        else :

                            print("Syntax error. Use: LIST_USERS")



                    elif(line[0]=="LIST_CONTENT") :

                        if (len(line) == 2) :

                            client.listcontent(line[1])

                        else :

                            print("Syntax error. Usage: LIST_CONTENT <userName>")



                    elif(line[0]=="DISCONNECT") :

                        if (len(line) == 2) :

                            client.disconnect(line[1])

                        else :

                            print("Syntax error. Usage: DISCONNECT <userName>")



                    elif(line[0]=="GET_FILE") :

                        if (len(line) == 4) :

                            client.getfile(line[1], line[2], line[3])

                        else :

                            print("Syntax error. Usage: GET_FILE <userName> <remote_fileName> <local_fileName>")



                    elif(line[0]=="QUIT") :

                        if (len(line) == 1) :
                            if (client._user_connected != ""):
                                client._stop_event.set()
                                client.disconnect(client._user_connected)
                                
                            break

                        else :

                            print("Syntax error. Use: QUIT")

                    else :

                        print("Error: command " + line[0] + " not valid.")

            except Exception as e:

                print("Exception: " + str(e))



    # *

    # * @brief Prints program usage

    @staticmethod

    def usage() :

        print("Usage: python3 client.py -s <server> -p <port>")





    # *

    # * @brief Parses program execution arguments

    @staticmethod

    def  parseArguments(argv) :

        parser = argparse.ArgumentParser()

        parser.add_argument('-s', type=str, required=True, help='Server IP')

        parser.add_argument('-p', type=int, required=True, help='Server Port')

        args = parser.parse_args()



        if (args.s is None):

            parser.error("Usage: python3 client.py -s <server> -p <port>")

            return False



        if ((args.p < 1024) or (args.p > 65535)):

            parser.error("Error: Port must be in the range 1024 <= port <= 65535");

            return False;

        

        client._server = args.s

        client._port = args.p



        return True





    # ******************** MAIN *********************

    @staticmethod

    def main(argv) :

        if (not client.parseArguments(argv)) :

            client.usage()

            return



        #  Write code here

        client.shell()

        print("+++ FINISHED +++")

    



if __name__=="__main__":

    client.main([])