#include <ESP32Servo.h>
#include <RF24.h>
#include <SPI.h>

const int x_pin = 16;
const int y_pin = 18;
const int light_pin = 38;
const int buzz_pin = 47;
const int CSN = 10;                   // pins for
const int CE = 9;                     // the radio 

float servo_angle_x = -99999;         // if set to something like 0 or -1, moving the joystick before a face is ever detected will then make it snap to,  
float servo_angle_y = -99999;         // for example 0 degrees. this makes it so the first time the servos move will be from detecting a face
bool face_detected = false;           
bool face_tracking_on = true;         // corresponds to blue/red LED (upper) on the remote 
bool light_sound_on = true;           // corresponds to blue/red LED (lower) on the remote
int previous_LB = 0;                  // LB = Light + Buzzer. for write_serial() so it knows the previous state
int previous_serial = 0;

const float max_freq_kHz = 2.0;       // alarm frequency cycles between 1.5-2.0 kHz
const float min_freq_kHz = 1.5;
bool freq_increasing;                 // to know when to increase or decrease buzzer frequency

int light_pwm = 1023;                 // pwm signal that drives flashlight, using analogWrite() so 10-bit: 0-1023.
float duty_cycle = 0.5;               // duty cycle of buzzer driving square wave
float frequency_kHz = 1.5;            // current square wave frequency
unsigned long previous_time = 0;      // in microseconds. time of the previous update_buzzer() call
int buzz_interval = 330;              // wanted time interval (micros) between buzzer HIGH-LOW writes

const int joy_stick_threshold = 100;  // threshold for joystick (x and y 10-bit values, so 0-1023)

Servo servo_x;                        // x servo is pan
Servo servo_y;                        // y is tilt

RF24 radio(CE, CSN);

const byte address[6] = "00001";      // radio address

char data_serial[10];                 // python sends a string of maximum length 9
int idx = 0;                          // current index of data_serial when writing the array one by one

void setup() {
  Serial.begin(9600); 
  SPI.begin(8, 3, 11);                // reconfiguring SPI pins for radio comms. (SCK, MISO, MOSI)
  radio.begin();
  radio.openReadingPipe(0, address);
  radio.startListening();
  radio.enableDynamicPayloads();      // using dynamic payloads since the payload size varies
  servo_x.attach(x_pin);
  servo_y.attach(y_pin);
  ledcAttach(light_pin, 20000, 10);   // driving flashlight with 20 kHz because lower frequencies made audible noise
  pinMode(buzz_pin, OUTPUT);
  analogWrite(light_pin, 0);
}

void loop() {
  // put your main code here, to run repeatedly:
  read_serial();
  move_servos();
  update_light();
  update_buzzer();
  read_RF();      // read_RF() can be hundreds of microseconds, so updating buzzer right after to make sure it's on time
  update_buzzer();
  write_serial();
}


// takes an array of integers, the amount of digits to read, and the first digit of the number we want, and returns 
// an integer
// int(character) returns the ascii number, ascii number for 0 is 48, so converting from ascii to regular numbers
int read_int(int first_index, int to_read, const char* data) {
  int exp = 0;
  int num = 0;
  for (int i = first_index + to_read - 1; i > first_index - 1; i--) {
    num += (int(data[i]) - 48) * pow(10, exp);
    exp++;
  }
  return num;
}

// reading serial data from python
// python's serial data is in the form "[x_length][y_length][x_angle][y_angle]",
// where x_length and y_length are the amount of digits in x_angle and y_angle, the respective angles to write to each 
// servo (degrees)
void read_serial() { 

  bool check_for_zero = true;                // python sends a 0 when no face is detected. tells the ESP when to stop

  while (Serial.available() > 0) {

    char character = Serial.read();

    if (check_for_zero && character == '0') {
      face_detected = false;
    }

    else if (character != '\n') {            // manually writing integers to an array, since Serial.read() only reads one character at a time
      data_serial[idx] = character;
      idx++;
      if (check_for_zero) {
        check_for_zero = false;
      }
    }

    else {
      data_serial[idx] = '\0';
      idx = 0;

      face_detected = true;

      // getting angles by accessing indices

      int read_x = int(data_serial[0]) - 48;
      int read_y = int(data_serial[1]) - 48;

      if (face_tracking_on) {
        servo_angle_x = read_int(2, read_x, data_serial);
        servo_angle_y = read_int(2 + read_x, read_y, data_serial);
      }

      // 2 + read_x is the first index of y
      
    }
  }
}

// moves the servos. this happens either if face tracking is on and python detects a face, or if face tracking is
// off and you move them with the joystick (if face_detected == false, read_serial() won't update the servo angles)
// x angle:
// 0 is all the way to the left, 180 all the way to the right
// y angle:
// 0 is all the way up, 180 all the way down
void move_servos() { 
  if (!face_tracking_on || face_detected) {

    // only writing if the values make sense
    if (servo_angle_x > 0 && servo_angle_x < 180) {
      servo_x.write(servo_angle_x);
    }
    if (servo_angle_y > 0 && servo_angle_y < 180) {
      servo_y.write(servo_angle_y); 
    }
  } 
}

// writing a pwm signal to the flashlight mosfet if light is on, or turning it off
void update_light() {
  if (light_sound_on && face_detected) {
    ledcWrite(light_pin, light_pwm);
  }

  else {
    ledcWrite(light_pin, 0);
  }
}


// manually writing high and low signals to drive the buzzer with a square wave. this function takes the duty cycle and
// frequency and calculates the length of how long the signal should be high and low respectively. it needs to switch
// between high and low at very specific times, so it leaves the signal either high or low (whichever should last longer) 
// and calls other functions in the meantime, then switches again on the next iteration. it only does this for one of
// the periods (high or low) and waits out the other one inside the function, since the program doesn't require strict
// timing anywhere else
void update_buzzer() {
  
  while (light_sound_on && face_detected && micros() - previous_time < buzz_interval) {
    // waiting
  }

  if (light_sound_on && face_detected && micros() - previous_time >= buzz_interval) {
    
    // oscillate frequency to create alarm sound
    if (frequency_kHz >= max_freq_kHz) {
      freq_increasing = false;
    }

    else if (frequency_kHz <= min_freq_kHz) {
      freq_increasing = true;
    }

    if (freq_increasing) {
      frequency_kHz += 0.0003;
    }

    else {
      frequency_kHz -= 0.0003;
    }

    // the algebra is different than in the latex doc because i have genuinely no idea what i did to get this form
    // when i did this a couple months ago but theyre algebraically the same and im not gonna change it here now to the simpler one
    // i derived in the latex doc
    int low_time = (1 / (frequency_kHz * (duty_cycle / (1 - duty_cycle) + 1))) * 1000; // in microseconds
    int high_time = (1 / frequency_kHz - low_time / 1000.0) * 1000;                    // in microseconds
    
    
    if (low_time > high_time) {
      digitalWrite(buzz_pin, HIGH);
      delayMicroseconds(high_time);
      digitalWrite(buzz_pin, LOW);
      buzz_interval = low_time;
      previous_time = micros();
    }

    else {
      digitalWrite(buzz_pin, LOW);
      delayMicroseconds(low_time);
      digitalWrite(buzz_pin, HIGH);
      buzz_interval = high_time;
      previous_time = micros();
    }
  }

  else if (!face_detected || !light_sound_on) {
    digitalWrite(buzz_pin, LOW);
  }
  
}

// reads radio data from the remote and changes values accordingly.
// data is in the form [servo_state][LB_state][brightness_lenght][volume_length][joy_x_length][joy_y_length]
// [brightness][volume][joy_x][joy_x], where servo_state and LB_state are 0 or 1, representing whether servos and 
// light + buzzer are on or off respectively, brightness_length, volume_length, joy_x_length, joy_y_length are 
// the amount of digits to read from the corresponding 10-bit analog values. brightness and volume are analog
// values for the flashlight brightness and buzzer loudness. joy_x and joy_y are the analog joystick values in 
// the corresponding directions
void read_RF() {
  if (radio.available()) { 
    int length = radio.getDynamicPayloadSize();
    char data_RF[23] = "";                         // radio data max length 22 characters
    radio.read(&data_RF, length);

    // taking boolean values and amount of digits to read
    int servo_state = int(data_RF[0]) - 48;
    int LB_state = int(data_RF[1]) - 48;           // LB = Light + Buzzer

    int read_brightness = int(data_RF[2]) - 48;
    int read_volume = int(data_RF[3]) - 48;
    int read_joy_x = int(data_RF[4]) - 48;
    int read_joy_y = int(data_RF[5]) - 48;

    // index of first digit of each value
    int brightness_first = 6;
    int volume_first = brightness_first + read_brightness;
    int joy_x_first = volume_first + read_volume;
    int joy_y_first = joy_x_first + read_joy_x;

    if (servo_state == 0) {
      face_tracking_on = false;
      int joy_x = read_int(joy_x_first, read_joy_x, data_RF);
      int joy_y = read_int(joy_y_first, read_joy_y, data_RF);

      // moving servos according to current joystick placement.
      // (0, 0) means joystick at top right and (1023, 1023) means bottom left, depends on joystick orientation.
      // joystick centered ideally at (512, 512), can fluctuate a fair bit so only moving servos if differs by over 100
      if (joy_x < 512 - joy_stick_threshold) {
        servo_angle_x += 0.1;
      }

      else if (joy_x > 512 + joy_stick_threshold) {
        servo_angle_x -= 0.1;
      }

      if (joy_y < 512 - joy_stick_threshold) {
        servo_angle_y -= 0.1;
      }

      else if (joy_y > 512 + joy_stick_threshold) {
        servo_angle_y += 0.1;
      }
    }

    else {
      face_tracking_on = true;
    }
  
    if (LB_state == 0) {
      light_sound_on = false;
    }

    else {
      light_sound_on = true;

      // perceived brightness and volume don't scale linearly, so applying gamma correction and mapping to experimentally found suitable values
      light_pwm = map(pow(map(read_int(brightness_first, read_brightness, data_RF), 0, 1023, 0, 100) / 100.0, 2.2) * 100, 0, 100, 50, 512);
      duty_cycle = map(pow(map(read_int(volume_first, read_volume, data_RF), 0, 1023, 0, 100) / 100.0, 1.7) * 100, 0, 100, 1, 70) / 100.0;
    }
  }
}

// writing via serial port to python whenever LB_state changes, so that the remote will also control whether python
// plays a sound effect
void write_serial() {
  if (previous_LB != light_sound_on || Serial.isConnected() != previous_serial) {                // checking when serial port is (dis)connected to python to fix a bug where python will/won't play the sound when it should/
    Serial.println(light_sound_on);                                                              // shouldn't, because otherwise python doesn't see the starting state, only when it changes
    previous_LB = light_sound_on;
    previous_serial = Serial.isConnected();
  }
}