// THE STATE SENDER
#define RESPONSE_LENGTH 100
class Sender{
private:
    // Backend
    Backend &backend; // output line
    char* request =NULL;
    char  response[RESPONSE_LENGTH];
    void (*onRespose)(char*);
    // Task
    TaskHandle_t taskHandle = NULL; // Used to pass back the created task's handle. 
    void task(); // the task function
    static void taskFunction( void *pvParameters ){((Sender*)pvParameters)->task();}
public:
    Sender(Backend &backend, int coreId, int taskPrio);

    void send_receive(char* request, void (*onRespose)(char*)); // keeps the pointer for a time
};