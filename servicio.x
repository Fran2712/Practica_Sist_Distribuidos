program SERVICIORPC {
    version SERVICIORPCVER{
        int peticion(string user_name<256>, string operacion<15>, string fichero<256>, string fecha<25>) = 1;
    } = 1;
} = 100486405;