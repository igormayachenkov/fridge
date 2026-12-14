// THE STATE SENDER
class Sender{
private:
    // Backend
    Backend &backend; // output line
    char* request =NULL;
    char* response=NULL;
    void (*onRespose)(char*);
    // Task
    TaskHandle_t taskHandle = NULL; // Used to pass back the created task's handle. 
    void task(); // the task function
    static void taskFunction( void *pvParameters ){((Sender*)pvParameters)->task();}
public:
    Sender(Backend &backend, int coreId, int taskPrio);

    void send_receive(char* request, char* response, void (*onRespose)(char*)); // keeps the pointers for a time
};