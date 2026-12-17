class Backend{
private:
    const char* host;
    const int   port;

public:
    Backend(const char* host, const int port):host(host),port(port){
    }
    
    bool send_receive(const char* message, char* response, int resp_len);

};


