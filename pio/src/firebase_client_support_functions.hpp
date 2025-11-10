#ifndef __FIREBASE_CLIENT_SUPPORT_FUNCTION_HPP__
#define __FIREBASE_CLIENT_SUPPORT_FUNCTION_HPP__

#define ENABLE_USER_AUTH
#define ENABLE_DATABASE
// #include <Arduino.h>
#include "Globals.h" //provides iData myData which has config files stored in it.
#include <FirebaseClient.h>
#include "ExampleFunctions.h" // Provides the functions used in the examples.
#include <string.h>
#include <WiFiClientSecure.h>

#include "mysecrets.h"
// #include <freertos/FreeRTOS.h>
// #include <freertos/task.h>



//function prototypes

void processData(AsyncResult &aResult);// Firebase async listener receiver function
//other prototypes
String getDataUUID();
String getDeviceMACAddress();
void dummyDataFlash();

//global data shared as a structre of data for easy access
//global variables
unsigned long ms = 0;
//variable to send
struct SensorData {
    String  deviceUUID;
    String  deviceMAC;
    float  Volt ;  
    float  Tilt ;
    float  Temperature;
    float  Gravity;
    
} ;

typedef struct SensorData sensorData;

// //FIREBASE JSON FUNCTIONALITY IS IMPLEMENTED HERE
// //?NOTE:  https://github.com/mobizt/FirebaseClient/blob/main/resources/docs/json_writer.md
object_t json, obj1, obj2, obj3, obj4, obj5;
JsonWriter writer;

uint32_t ts = 0; //timestamp

// Authentication
//UserAuth user_auth(Web_API_KEY, USER_EMAIL, USER_PASS); //this gets your user authenticated token that expired in 1hr => under idToken
 UserAuth user_auth(myData.fbApiKey, myData.fbUserEmail, myData.fbUserPass);
//! FOR AUTHENTICATION WE WILL HAVE TO INITALIZE A POINTER THAT WE WILL POPULATE LATER ON WITH THE CORRECT VALUES AFTER THE READCONFIG() FUNCTION HAS BEEN IMPLEMENTED


FirebaseApp app;

SSL_CLIENT ssl_client;

using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client);
RealtimeDatabase Database;

void authenticateLoader(){
    //printing out credentials
    // Serial.print("Using Firebase RTDB URL: ");
    // Serial.println(myData.fbDatabaseURL);
    // Serial.print("using email: ");
    // Serial.println( myData.fbUserEmail);       
    // Serial.print("using password: ");
    // Serial.println( myData.fbUserPass);   
    // Serial.print("Using API Key: ");
    // Serial.println( myData.fbApiKey);

    
    user_auth = UserAuth (myData.fbApiKey, myData.fbUserEmail, myData.fbUserPass);
 }

void firebase_functionality_init(){
    //init firebase sensitive elements
    // Configure SSL client
    set_ssl_client_insecure_and_buffer(ssl_client);
    initializeApp(aClient, app, getAuth(user_auth), processData, "🔐 authTask"); 

    app.getApp<RealtimeDatabase>(Database);
    Database.url(myData.fbDatabaseURL);
    //device_id_temp = getDeviceMACAddress();//get device MAC address

    return;
}

//! coz of lack of loop function in rtos -or rtos functionality is esp8266/ 
//we will make a polling function to handle firebase app communication to ensure that each sent item is processed correctly
// creating an rtos task that iterates throught the app,loop to keep the forebase async function active/*
/*
void firebase_loop_task(void *parameter){ //this will be called in the setup section if the person has enabled firebase server connection.
    while (1) {
        app.loop();
        vTaskDelay(10 / portTICK_PERIOD_MS); // Adjust the delay as needed
    }
}
*/
void firebase_loop_task(){ //this will be called in the setup section if the person has enabled firebase server connection.
    
    app.loop();
         //how to call it in the setup function
         //if firebase is active
        /*
        
        */
    
}

int sleep_Flag = 0; //firebase uses to initate sleep based on feedback after submitting the messages
// 200 -ok then sleep any other code is not okay.

int getSensorData_and_send_to_firbaseRTDB(sensorData *passedSensorData ){ //this is the sensor data from a saved struct that we are going to oganize and send here
    // if (app.ready())
    // {
      //clear previous data 
        json.clear();
        obj1.clear();
        obj2.clear();
        obj3.clear();
        obj4.clear();
        obj5.clear();

        String path = "/Devices/Devices/" + passedSensorData->deviceMAC;

        writer.create(obj1, "Temperature",number_t(passedSensorData ->Temperature,2));
        writer.create(obj2, "Tilt", number_t(passedSensorData->Tilt, 2));
        writer.create(obj3, "volt", number_t(passedSensorData->Volt, 2));
        writer.create(obj4, "gravity", number_t(passedSensorData->Gravity, 2));
        // Add an ID field
        writer.create(obj5, "device_id", string_t(passedSensorData->deviceMAC));
        writer.join(json, 5 ,obj5, obj1, obj2, obj3, obj4);
        

        // Push the int value

        Serial.print("Sending value to the server with unique device_id ");
        Serial.print( path);
        Serial.print(": ");
        Serial.println(json);    

        //Database.push<String>(aClient, path.c_str(), FBjsonString, processData, "RTDB_Send_String");
      //  float floatValue = 0.01 + random (0,100);
      Database.set(aClient, path.c_str(), json, processData, "RTDB_Send_realtime_data"); //this sets and maintains realtime data - for easy ontime viewing on an app/user side
      String device_id_and_data_id = getDataUUID();
      String log_path = "/Devices/logs/" + passedSensorData->deviceMAC;
      Database.push(aClient, log_path.c_str(), json, processData, "RTDB_Log_Data"); //this pushes data to a list - for historical data logging
    // }
    return sleep_Flag;
}


void processData(AsyncResult &aResult)
{
    // Exits when no result is available when calling from the loop.
    if (!aResult.isResult())
    {
        sleep_Flag = 0;
        return ;
    }

    if (aResult.isEvent())
    {
        Firebase.printf("Event task: %s, msg: %s, code: %d\n", aResult.uid().c_str(), aResult.appEvent().message().c_str(), aResult.appEvent().code());
        sleep_Flag = 0;
    }

    if (aResult.isDebug())
    {
        Firebase.printf("Debug task: %s, msg: %s\n", aResult.uid().c_str(), aResult.debug().c_str());
        sleep_Flag = 0;
    }

    if (aResult.isError())
    {
        Firebase.printf("Error task: %s, msg: %s, code: %d\n", aResult.uid().c_str(), aResult.error().message().c_str(), aResult.error().code());
        sleep_Flag = 0;
    }

    if (aResult.available())
    {
        if (aResult.to<RealtimeDatabaseResult>().name().length())
            Firebase.printf("task: %s, name: %s\n", aResult.uid().c_str(), aResult.to<RealtimeDatabaseResult>().name().c_str());
        Firebase.printf("task: %s, payload: %s\n", aResult.uid().c_str(), aResult.c_str());
        sleep_Flag = 1;
    }
    
}


String getDataUUID()
{
   // This is how Firebase generate UUID when you calling Push.

    // Push UUID generator, https://gist.github.com/mikelehen/3596a30bd69384624c11

    /**
     * Fancy ID generator that creates 20-character string identifiers with the following properties:
     *
     * 1. They're based on timestamp so that they sort *after* any existing ids.
     * 2. They contain 72-bits of random data after the timestamp so that IDs won't collide with other clients' IDs.
     * 3. They sort *lexicographically* (so the timestamp is converted to characters that will sort properly).
     * 4. They're monotonically increasing.  Even if you generate more than one in the same timestamp, the
     *    latter ones will sort after the former ones.  We do this by using the previous random bits
     *    but "incrementing" them by 1 (only in the case of a timestamp collision).
     */

    // Modeled after base64 web-safe chars, but ordered by ASCII.
    static char PUSH_CHARS[] = "-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz";

    // Timestamp of last push, used to prevent local collisions if you push twice in one ms.
    static long long lastPushTime = 0;

    // We generate 72-bits of randomness which get turned into 12 characters and appended to the
    // timestamp to prevent collisions with other clients.  We store the last characters we
    // generated because in the event of a collision, we'll use those same characters except
    // "incremented" by one.
    char lastRandChars[72] = "";
    char timeStampChars[9] = "";

     ts = get_ntp_time();

    long long now = ts * 1000LL;

    srand(now);

    bool duplicateTime = (now == lastPushTime);
    lastPushTime = now;

    for (int i = 7; i >= 0; i--)
    {
        timeStampChars[i] = PUSH_CHARS[(int)(now % 64)];
        now = now / 64;
    }

    // We should have converted the entire timestamp.
    if (now != 0)
        return String();

    timeStampChars[8] = '\0';

    String id = timeStampChars;

    if (!duplicateTime)
    {
        for (int i = 0; i < 12; i++)
        {
            double fl = ((double)rand() / (double)(RAND_MAX + 1.0)) * 64;
            lastRandChars[i] = (char)floor(fl);
        }
    }
    else
    {
        // If the timestamp hasn't changed since last push, use the same random number, except incremented by 1.
        int val = 0;
        for (int i = 11; i >= 0 && lastRandChars[i] == 63; i--)
        {
            val = i;
            lastRandChars[i] = 0;
        }

        if (val >= 0)
            lastRandChars[val]++;
    }

    for (int i = 0; i < 12; i++)
        id += PUSH_CHARS[(int)lastRandChars[i]];

    // Length should be 20.
    if (id.length() != 20)
        return String();

    return id;
}
String getDeviceMACAddress()
{
  // Get MAC address of the device
  String macAddress = WiFi.macAddress();
  // Remove colons from MAC address
  macAddress.replace(":", "");
  return macAddress;
}
void dummyDataFlash(sensorData *passedSensorStorage) //FILE WITH DUMMY DATA
{
  // triggers the LED
  passedSensorStorage->Volt = random(0, 3300)/1000.0;
  
  passedSensorStorage->Tilt = random(0, 18000)/100.0;
  passedSensorStorage->Temperature = random(2000, 3000)/100.0;
  passedSensorStorage->Gravity = 0.98;
  
}

#endif // __FIREBASE_CLIENT_SUPPORT_FUNCTION_HPP__