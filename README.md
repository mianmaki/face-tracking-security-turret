# Face Tracking Security Turret

## Overview

A remote controlled turret that uses a camera able to detect a human face, and does various actions upon detecting one.
It's intended to act as a security system of sorts, as it highlights the face with a flashlight, as well as plays an
alarm sound upon detecting the face of a potential intruder. It also includes a wireless remote that allows the you
to control the turret in various ways.

## Features

 - Accurate human face detection
 - Accurate real-time 3D face tracking and automatic turret aiming
 - Flashlight for illuminating the face, with adjustable brightness         *
 - Alarm sound with adjustable volume                                       *
 - Manual turret aiming via joystick                                        *
 - Wireless remote control for adjusting turret parameters


Sections marked with * are features controlled by the remote.

## Demonstration

## System architecture
```text

                                       ┌─────────────────────────┐
                                       │     Python, OpenCV      │   playsound3  ┌────────────┐        
                                       │ Camera -> Face detection│──────────────►│Sound effect│ 
                                       │ Logic                   │               └────────────┘
                                       └─────────────────────────┘
                                                    │
                                                    │
                                                    │
                                                    │Serial
                                                    │
                                                    │
                                                    │
                                                    ▼
                                          ┌─────────────────┐	                ┌────────────────┐
                                          │      ESP32      │                   │     Remote     │
                                          │GPIO             │      Wireless     │ Buttons        │
                                          │PWM              │◄──────────────────│ Potentiometers │
                                          │NRF24L01         │                   │ LEDs           │
                                          │Logic       	    │                   │ Joystick       │
                                          └─────────────────┘                   │ NRF24L01       │
                                                    │                           └────────────────┘
                                                    │
                                                    │
                                                    │Controls
                                                    │
                                                    │
                                   ┌────────────────┼────────────────┐
                                   │                │                │
                                   ▼                ▼                ▼	
                                ┌─────┐        ┌──────────┐       ┌──────┐  
                                │Servo│        │Flashlight│       │Buzzer│	    
                                └─────┘        └──────────┘       └──────┘	
```							   
## How it works

### Face detection with OpenCV
OpenCV allows Python to control your computer's webcam with a machine learning algorithm, that is trained on data
consisting of human faces, which makes it possible for the webcam to detect when a face is visible on the camera. 
Using a built-in function that detects the face also simultaneously returns coordinates of a rectangle drawn around it.
Utilizing these coordinates as well as knowing the resolution and FOV of the camera allows us to use trigonometry to 
calculate the necessary angles to turn a servo motor to point in the direction of the face. To see how the relevant
formulas are derived, see XXXXXXXXXXXXXX.
### Serial communication between Python and ESP32
Once the Python script has figured out what angle to turn the servo motors to, it needs to send that over to the ESP32
controlling them. This is achieved via serial communication by using a USB cable connecting the ESP32 to the computer.
Using PySerial, we can transmit and receive data via the serial port, allowing the ESP32 to process the data accordingly.
### Flashlight
The flashlight in question is the unscrewed head of an old UK4*AA flashlight. Since it wants to be powered from 6V, 
the ESP32 controls its state as well as its brightness by driving a MOSFET gate with a PWM signal (with 2 NPNs, 
since 3V3 isn't high enough to activate the MOSFET gate properly)
### Alarm
The alarm sound is created by driving a passive buzzer with an AC signal. In order to replicate an actual alarm sound,
the frequency needs to be constantly changing over time (changing tone). In addition, the volume (square wave duty cycle)
needs to also be adjustable. To achieve both of these, the ESP32 generates the according square wave manually by
turning a GPIO pin high or low thousands of times per second. The formulas for calculating the shape of the square
wave from frequency and duty cycle are derived in XXXXXXXXXXXX.
### Remote control
Using 2 NRF24L01 modules, we can make 2 microcontrollers communicate wirelessly. The remote is equipped with an
Arduino Uno, which reads voltages from the remote circuit, creates a message containing the desired turret
parameters, and sends them to the ESP32.
### Adjusting parameters
The remote uses 2 sets of buttons, determining whether the servos and the flashlight & buzzer are ON/OFF respectively,
which can be seen visually by looking at whether the blue or red LED of the corresponding set of buttons is on. To
make one of the two LEDS stay on indefinitely and turn the other off with a button press, a transistor-based SR latch
is implemented. The Arduino reads the (digital) voltage at one of the LEDS, and then knows whether to transmit ON or OFF to the
ESP32, determined exlusively by whether its lit up or not. Brightness and volume control are implemented by turning
a potentiometer dial, where the Arduino reads the analog value from the potentiometer's output. Manually controlling
the servos is done similarly by reading analog values from the joystick module's pins.
### C++ Parallel processes
The ESP32 needs to execute various tasks simultaneously, including but not limited to:

	• Reading serial data from Python
	• Moving servo motors
	• Driving flashlight with PWM
	• Manually writing highs and lows to a GPIO pin to drive the buzzer
	• Reading data from the remote

Particularly driving the buzzer requires strict timing, since times between each digital write are in the range of hundreds of
microseconds. To make the ESP32 be able to do everything simultaneously, the program executes tasks in between each
digital write, instead of simply waiting to get the timing right. To make the buzzer still sound clean, it needs to keep track
of the time between the previous digital write to be able to complete other pending tasks in the meantime and make it in time to do 
the next digital write.

## Hardware

### Components
### Schematic
### Wiring

## Setup, Installation and Operation
### Dependencies
### Hardware setup
### Software setup
### Operation

## License
