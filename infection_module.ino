//[AMM_Command]type=START_SIM
#pragma GCC push_options
#pragma GCC optimize ("O1")

#define BIN_NAME "amm-module"
// ------------------------------------------------------------------------------------------
// Infection Module Setup
#include <OneWire.h> // Thermocouple Library
#include <Adafruit_MAX31856.h> // Amplifier for thermocouple
// #define RELAY_PIN A1 // Outputs to relay
#define inPin 10 // Input from thermister
const int Setpoint = 75;
const int RELAY_PIN = 5;

OneWire ds(inPin);

// Use software SPI: CS, DI, DO, CLK
//Adafruit_MAX31856 maxthermo = Adafruit_MAX31856(10, MOSI, MISO,SCK);
// use hardware SPI, just pass in the CS pin
Adafruit_MAX31856 maxthermo = Adafruit_MAX31856(10);
// use hardware SPI, pass in the CS pin and using SPI1
//Adafruit_MAX31856 maxthermo = Adafruit_MAX31856(10, &SPI1);

//#define KEY_NAME_VALUE_FEEDBACK
uint8_t debug_level = 0;
#define BAUDRATE 115200             //Open the serial port at 115200 baud

// ---------------------------------------------------------------------------------------------
// simulation control
uint8_t sim_state = 0;  //  0-stopped; 1-running; 2-paused

// ---------------------------------------------------------------------------------------------
// AMM core communication variables
boolean tagged = false;
String key = "";
String _name = "";
String value = "";
String current_capability = "";
boolean current_enabled = false;

// ---------------------------------------------------------------------------------------------
// capability enabled flags
boolean chest_rise_capability = true;         // true for debugging, false for standard AMM operation, not yet enforced

float CoreTemperature = 0.0;      // [bpm] set default CoreTemperature
uint32_t currentTime;                      // current time stamp in main loop


#ifdef SERIAL_RX_BUFFER_SIZE
#undef SERIAL_RX_BUFFER_SIZE
#define SERIAL_RX_BUFFER_SIZE 256
#endif // SERIAL_RX_BUFFER_SIZE

// ---------------------------------------------------------------------------------------------
/* This is the standard setup() function. It begins serial communication with
   the AMM DDS Serial Bridge. It then publishes this module's custom
   configuration data.

   All modules must implement the 3 steps of the handshake process with AMM:
   1) Publish their configuration data including:
     a) module info
     b) capabilities
     c) published data by capability
     d) subscribed data by capability
     e) custom configuration fields by capability
   2) Process configuration data and enable capabilities
   3) Publish initial operation status (and subsequent change to status)
*/

///////////////// Begin SETUP
void setup() {

  // Open serial communications
  Serial1.begin(BAUDRATE);
  Serial1.println(F("[AMM_Diagnostics_Log_Record]type=info;payload=AMM module MCU starting up"));

  // setup code goes here

  printConfig();
  Serial1.println(F("[AMM_Diagnostics_Log_Record]type=info;payload=Awaiting configuration"));
  // -----------------------------------------------------------------------------------------------------
  // starting thermocouple code setup
  pinMode(RELAY_PIN, OUTPUT);

  Serial.begin(115200);
  while (!Serial) delay(10);
  Serial.println("MAX31856 thermocouple test");

  if (!maxthermo.begin()) {
    Serial.println("Could not initialize thermocouple.");
    while (1) delay(10);
  }

  maxthermo.setThermocoupleType(MAX31856_TCTYPE_J);

  Serial.print("Thermocouple type: ");
  switch (maxthermo.getThermocoupleType() ) {
    case MAX31856_TCTYPE_B: Serial.println("B Type"); break;
    case MAX31856_TCTYPE_E: Serial.println("E Type"); break;
    case MAX31856_TCTYPE_J: Serial.println("J Type"); break;
    case MAX31856_TCTYPE_K: Serial.println("K Type"); break;
    case MAX31856_TCTYPE_N: Serial.println("N Type"); break;
    case MAX31856_TCTYPE_R: Serial.println("R Type"); break;
    case MAX31856_TCTYPE_S: Serial.println("S Type"); break;
    case MAX31856_TCTYPE_T: Serial.println("T Type"); break;
    case MAX31856_VMODE_G8: Serial.println("Voltage x8 Gain mode"); break;
    case MAX31856_VMODE_G32: Serial.println("Voltage x8 Gain mode"); break;
    default: Serial.println("Unknown"); break;
  }

  maxthermo.setConversionMode(MAX31856_ONESHOT_NOWAIT);
}
/////////////////// End SETUP

// ---------------------------------------------------------------------------------------------
/////////////////// Begin MAIN LOOP
/* This is the standard loop() function. It process one character of serial
   input from the AMM DDS Serial Bridge. It also processes any signal input
   from pins or grove sensors and publishes messages to the AMM DDS Serial
   Bridge. Messages have a key, a name, and an optional value and take the form
   of [KEY]NAME or [KEY]NAME=VALUE. Incoming messages are handled in another
   function, but this function will need to be modified to handle sensor input
   and publish messages to the AMM DDS Serial Bridge.
*/

void loop() {

  // process one character of serial input at a time
  while (Serial1.available()) processCharacter(Serial1.read());

  currentTime = millis();    // grab current time stamp
  if ( debug_level >= 3 ) {
    writeDebugInfo(); // write debug output to serial periodically
  }
  // --------------------------------------------------------------------------------------------
  // start thermo test
  // trigger a conversion, returns immediately
  maxthermo.triggerOneShot();

  //
  // here's where you can do other things 
  //If started (sim_state = 1), heating occurs based on conditional statement. If paused (sim_state = 2), relay switches to NO and stops heating.
  // If reset (sim_state = 0), initial if statement applies based on conditional statement.
if  ( sim_state == 1 ){
  if (maxthermo.readThermocoupleTemperature() < Setpoint && CoreTemperature > 37.94) {
    digitalWrite(RELAY_PIN, HIGH);
    //Serial1.println("Working");
    //Serial1.println(maxthermo.readThermocoupleTemperature());
  }
  else if (maxthermo.readThermocoupleTemperature() > Setpoint) {
    digitalWrite(RELAY_PIN, LOW);
    //Serial.println("Relay turned off");
  }
  // delay(500); // replace this with whatever

  // check for conversion complete and read temperature
  // if (maxthermo.conversionComplete()) {
   //Serial.println(maxthermo.readThermocoupleTemperature());
  //} 
  //else {
    //Serial.println("Conversion not complete!");
  }
else if (sim_state == 2){
  digitalWrite(RELAY_PIN, LOW);
}
else if (sim_state == 0) {
  if (maxthermo.readThermocoupleTemperature() < Setpoint && CoreTemperature > 37.94) {
    digitalWrite(RELAY_PIN, HIGH);
    //Serial1.println("Working");
    //Serial1.println(maxthermo.readThermocoupleTemperature());
  }
  else {
    digitalWrite(RELAY_PIN, LOW);
}}
}



/////////////// End main loop

void writeDebugInfo() {
  // write debug output to serial periodically
  static uint32_t lastDebug2Serial = 0;             // maintain time for periodic serial output
#define DEBUG_PERIOD 2000

  if ( currentTime - lastDebug2Serial > DEBUG_PERIOD ) {
    lastDebug2Serial = currentTime;

    if ( sim_state == 1 ) {    // output debug info while sim is running
      Serial1.print(F("[AMM_Diagnostics_Log_Record]type=debug;payload=CoreTemperature = ")); Serial1.println(CoreTemperature);
    }
  }
}

// ---------------------------------------------------------------------------------------------
// AMM core communication functions

/* This function is called as part of publishing configuration and reporting
   status.

   You will need to modify the module name, manufacture, model, serial number,
   and module version data for your specific module.
*/

void printModuleInfo() {
  Serial1.print(F("  <module name=\"AMM_Module\" manufacturer=\"CREST\" model=\"DEFAULT\" serial_number=\"123456\" module_version=\"1.0.0\">"));
}

/* This function is called by processCharacter() when a key/name/value set has
   been parsed. You will need to modify this function to process incoming
   serial messages.

   Examples of key/name and key/name/value sets are below:

   [AMM_Command]DO_THIS_THING
   [AMM_Node_Data]Cardiovascular_Heart_Rate=72
   [AMM_Pain_Response]TBD
   [Scenario]scenario_name=id
   [Capability]cap_name=true/false
   [Config_Data]field_name=field_value
   [Config_Data]sound_alarm=false
*/
inline void processKeyNameValue(String k, String n, String v) {
#ifdef KEY_NAME_VALUE_FEEDBACK
  Serial1.print(F("key("));
  Serial1.print(k);
  Serial1.print(F(") name("));
  Serial1.print(n);
  Serial1.print(F(") value("));
  Serial1.print(v);
  Serial1.println(F(")"));
  Serial1.flush();
#endif // KEY_NAME_VALUE_FEEDBACK

  if (k.equals(F("AMM_Command"))) {
    if (v.equals(F("START_SIM"))) {
      sim_state = 1;
    }
    else if (v.equals(F("PAUSE_SIM"))) {
      Serial1.println(F("received PAUSE_SIM "));
      sim_state = 2;
    }
    else if (v.equals(F("RESET_SIM"))) {
      Serial1.println(F("received RESET_SIM "));
      sim_state = 0;
      CoreTemperature = 0; // restarts with update from physiology engine
    }
  }

  else if (k.equals(F("Scenario"))) {
    // clear old capabilities
    // capabilities not currently in use in scenario definitions, keep all enabled
  }
  else if (k.equals(F("AMM_Node_Data"))) {
    // ---------------------------------------
    if (n.equals(F("Energy_Core_Temperature"))) {
      float _CoreTemperature = v.toFloat();
      Serial1.print(F("[AMM_Diagnostics_Log_Record]type=debug;payload=_CoreTemperature = "));// Serial1.println(_CoreTemperature);
      Serial1.print(F("[AMM_Diagnostics_Log_Record]type=debug;payload=_ThermocoupleTemperature = ")); Serial1.println(maxthermo.readThermocoupleTemperature());
      if ( _CoreTemperature >= 0.0 && _CoreTemperature <= 120 ) {     // range check
        CoreTemperature = _CoreTemperature;
        Serial1.print(F("[AMM_Diagnostics_Log_Record]type=debug;payload=new CoreTemperature = ")); Serial1.println(CoreTemperature);
      } else {
        Serial1.print(F("[AMM_Diagnostics_Log_Record]type=error;payload=Energy_Core_Temperature out of range [0, 120]: "));
        Serial1.println(_CoreTemperature);
      }
    }
  }
  else if (k.equals(F("AMM_Render_Modification"))) {
    // -------------------------------------------------
    Serial1.println(CoreTemperature);
  }

  else if (k.equals(F("Capability"))) {
    current_capability = n;
    current_enabled = !v.equalsIgnoreCase(F("FALSE"));
  }
  else if (k.equals(F("/Capability"))) {
    // ---------------------------------------

    if (current_capability.equals(F("chest_rise"))) {
      chest_rise_capability = current_enabled;
      if (chest_rise_capability) {
        printStatus(F("chest_rise"), F("OPERATIONAL"), F(""));
      }
    }
  }

  else if (k.equals(F("Config_Data"))) {

    if (current_capability.equals(F("debug"))) {
      if (n.equals(F("debug_level"))) {
        uint16_t _value = v.toInt();
        if ( _value >= 0 && _value <= 3 ) {     // range check
          debug_level = _value;
          Serial1.print(F("[AMM_Diagnostics_Log_Record]type=info;payload=[Config_Data]debug level set to: "));
          Serial1.println(_value);
        }
      }
    }

  } // end [Config_Data]
}
/* This function processes a single character if serial input.

   <There should be no need to edit this function.>
*/
inline void processCharacter(char c) {
  if (c == '\r' || c == '\n') {
    /*int bracket = value.lastIndexOf('[');
      String echo = value.substring(bracket);
      Serial1.println("");
      Serial1.println("Got: " + echo);*/

    if (tagged) {
      value = '[' + key;
      key = "";
    }
    if (key.length() + value.length() > 0) {
      if (value.length() > 0) {
        int type = value.indexOf(F("type="));
        if (type > -1) {
          int sc = value.indexOf(';', type + 5);
          if (sc == -1) sc = value.length();
          _name = F("type");
          value = value.substring(type + 5, sc);
        }
        else {
          int eq = value.indexOf('=');
          if (eq > -1) {
            _name = value.substring(0, eq);
            value = value.substring(eq + 1, value.length());
          }
        }
      }

      processKeyNameValue(key, _name, value);
    }
    tagged = false;
    _name = "";
    key = "";
    value = "";
  }
  else if (tagged) {
    if (c == ']') tagged = false;
    else key = key + c;
  }
  else {
    if (c == '[' && key.length() + value.length() == 0) tagged = true;
    else {
      value = value + c;
    }
  }
}

/* This function will print the AMM operational status over Serial1.
   This needs to be called for each enabled capability after setup is complete
   and whenever the operational status of that capability changes.
   params:
     capability - the name of the capability whose status you are reporting
     status - either "OPERATIONAL", "HALTING_ERROR", or "IMPENDING_ERROR"
     message - for informational purposes

   <There should be no need to edit this function.>
*/
void printStatus(String capability, String status, String message) {
  Serial1.print(F("<?xml version=\"1.0\" encoding=\"utf-8\"?>"));
  Serial1.print(F("<AMMModuleStatus>"));
  printModuleInfo();
  Serial1.print(F("    <capabilities>"));
  Serial1.print(F("<capability name=\""));
  Serial1.print(capability);
  Serial1.print(F("\" status=\""));
  Serial1.print(status);
  if (message.length() > 0) {
    Serial1.print(F("\" message=\""));
    Serial1.print(message);
  }
  Serial1.print(F("\"/>"));
  Serial1.print(F("    </capabilities>"));
  Serial1.print(F("  </module>"));
  Serial1.println(F("</AMMModuleStatus>"));
  Serial1.flush();
}

/* This function will print the configuration data for this module over serial.
   Modify this section to define each capability of this module.
   Each capability should declare which topics are published, which topics are
   subscribed to, and what configuration data is required.
*/
//    [AMM_Command]ARM_L_MEDS_SUCCINYLCHOLINE_140MG
inline void printConfig() {
  Serial1.print(F("<?xml version=\"1.0\" encoding=\"utf-8\"?>"));
  Serial1.print(F("<AMMModuleConfiguration>"));
  printModuleInfo();
  Serial1.print(F(" <versions>"));
  Serial1.print(F("  <data name=\"amm_core_version\" minimumVersion=\"1.0.0\"/>"));
  Serial1.print(F("  <data name=\"amm_specification_version\" minimumVersion=\"1.0.0\"/>"));
  Serial1.print(F(" </versions>"));
  Serial1.print(F(" <capabilities>"));

  Serial1.print(F("  <capability name=\"WoundModel\">"));
  Serial1.print(F("   <subscribed_topics>"));
  Serial1.print(F("    <topic name=\"AMM_Node_Data\" nodepath=\"Energy_Core_Temperature\"/>"));
  Serial1.print(F("    <topic name=\"AMM_Command\"/>"));
  Serial1.print(F("    <topic name=\"AMM_Render_Modification\"/>"));
  Serial1.print(F("   </subscribed_topics>"));
  Serial1.print(F("   <published_topics>"));
  Serial1.print(F("   </published_topics>"));
  Serial1.print(F("  </capability>"));

  Serial1.print(F(" </capabilities>"));
  Serial1.print(F("</module>"));
  Serial1.println(F("</AMMModuleConfiguration>"));
  Serial1.flush();
}

#pragma GCC pop_options
