#include "server.h"
#include <signal.h>



int main(){
    signal(SIGPIPE, SIG_IGN); 
    Server server;
    create(&server, 9999, "char *");
    initialize_events(&server);
    event_loop(&server);
}