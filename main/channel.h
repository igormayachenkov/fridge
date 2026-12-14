class Channel{
    private:
        const char* name;
        DS18B20 sensor;
        TM1637 display;
        char str[16];
    public:
        float temp = 99.0f;
        DS18B20_error errorSensor  = E_DS18B20_OK;
        TM1637_error  errorDisplay = E_TM1637_OK;
        int hasError() {return errorSensor!=E_DS18B20_OK || errorDisplay!=E_TM1637_OK;}


        Channel(const char* name, gpio_num_t gpioSensor, gpio_num_t gpioDisplayClk, gpio_num_t gpioDisplayDio):
            sensor (gpioSensor),
            display(
                gpioDisplayClk,gpioDisplayDio,
                false //verify ACK 
            )
        {
            this->name = name;
        }

        void init(){
            ESP_LOGI(name, "Channel init");
            try{
                display.init();
            }catch(TM1637_error e){
                ESP_LOGE(name,"displayF.init() error code: %d",e);
            }

            try{
                sensor.init();
            }catch(DS18B20_error e){
                ESP_LOGE(name,"sensorC.init() error code: %d",e);
            }
        }

        void loop(){

            // READ TEMPERATURE
            try{
                temp = sensor.readTempereture();
                errorSensor = E_DS18B20_OK;
                ESP_LOGI(name, "Sensor [GPIO_%d] temp: %.2f", sensor.getLineGPIO(), temp);
            }catch(DS18B20_error e){
                errorSensor = e;
                ESP_LOGE(name,"Sensor error code: %d",e);
            }

            // DISPLAY
            try{
                if(errorSensor==E_DS18B20_OK){
                    // Show temperature
                    //sprintf(str,"%3.0f*",tempF);
                    sprintf(str,"%4.0f",temp*10);
                }else{
                    // Show error
                    sprintf(str,"E%d  ",errorSensor);
                }
                display.write_string(str, 0);
                display.set_brightness(2);
                errorDisplay = E_TM1637_OK;
            }catch(TM1637_error e){
                errorDisplay = e;
                ESP_LOGE(name,"display error code: %d",e);
            }
        }
};