#include <RF24.h>
#include <string.h>

// pins for reading values
int brightness_pin = A0;
int volume_pin = A1;
int joy_x_pin = A2;                               // apparently i essentially connected these wrong during development but for the orientation i'm holding the joystick it works specifically with the code like this
int joy_y_pin = A3;                               // so in reality VRx is connected to A3 and vice versa on my setup, depending on what orientation you want to hold the joystick in you they might need to be swapped
int CNS = 10;                                     // radio 
int CE = 9;                                       // pins
int read_servo_state = 4;
int read_LB_state = 7;                            // LB = Light + Buzzer

RF24 radio(CE, CNS);

const byte address[6] = "00001";                  // radio address. same address on receiver
char data[23];                                    // transmitted data has a max length of 22 characters

void setup() {

  pinMode(brightness_pin, INPUT);
  pinMode(volume_pin, INPUT);
  pinMode(joy_x_pin, INPUT);
  pinMode(joy_y_pin, INPUT);
  pinMode(read_servo_state, INPUT);
  pinMode(read_LB_state, INPUT);

  // preparing radio

  radio.begin();
  radio.stopListening();
  radio.openWritingPipe(address);
  radio.enableDynamicPayloads();                   // using dynamic payloads since the payload size varies
}

void loop() {

  // reading raw pin values

  int brightness = analogRead(brightness_pin);
  int volume = analogRead(volume_pin);
  int joy_x = analogRead(joy_x_pin);
  int joy_y = analogRead(joy_y_pin);
  int servo_state = digitalRead(read_servo_state);
  int LB_state = digitalRead(read_LB_state);

  // calculating how many digits each value has so ESP can process it nicely

  char brightness_length[5];
  char volume_length[5];
  char joy_x_length[5];
  char joy_y_length[5];
  // state is always 0 or 1, one character

  snprintf(brightness_length, sizeof(brightness_length), "%d", brightness);
  snprintf(volume_length, sizeof(volume_length), "%d", volume);
  snprintf(joy_x_length, sizeof(joy_x_length), "%d", joy_x);
  snprintf(joy_y_length, sizeof(joy_y_length), "%d", joy_y);

  int brightness_len = strlen(brightness_length);
  int volume_len = strlen(volume_length);
  int joy_x_len = strlen(joy_x_length);
  int joy_y_len = strlen(joy_y_length);

  snprintf(data, sizeof(data), "%d%d%d%d%d%d%d%d%d%d", servo_state, LB_state, brightness_len, volume_len, joy_x_len, joy_y_len, 
                                                                  brightness, volume, joy_x, joy_y);

  // data is in the form [servo_state][LB_state][brightness_lenght][volume_length][joy_x_length][joy_y_length]
  // [brightness][volume][joy_x][joy_x], where servo_state and LB_state are 0 or 1, representing whether servos and 
  // light + buzzer are on or off respectively, brightness_length, volume_length, joy_x_length, joy_y_length are 
  // the amount of digits to read from the corresponding 10-bit analog values. brightness and volume are analog
  // values for the flashlight brightness and buzzer loudness. joy_x and joy_y are the analog joystick values in 
  // the corresponding directions
  radio.write(&data, strlen(data) + 1);
} 
