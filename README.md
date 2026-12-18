# Face Tracking Security Turret

## Overview

A remote controlled turret that uses a camera able to detect a human face, and does various actions upon detecting one. It's intended to act as a security system of sorts, as it highlights the face with a flashlight, as well as plays an alarm sound upon detecting the face of a potential "intruder". It also includes a wireless remote that allows the you to control the turret in various ways.

## Features

 - Accurate human face detection
 - Accurate real-time 3D face tracking and automatic turret aiming
 - Flashlight for illuminating the face, with adjustable brightness         *
 - Alarm sound with adjustable volume                                       *
 - Manual turret aiming via joystick                                        *
 - Wireless remote control for adjusting turret parameters


Sections marked with * are features controlled by the remote.

## Demonstration

https://drive.google.com/file/d/1_KzD5nqMKDo5vPL7d8fYRtz-CWyAJIqR/view?usp=sharing

https://drive.google.com/file/d/17l-WGN9NXKBPblyHM_epWLk5UYizc9Ti/view?usp=sharing

An explanation of how to actually use the turret is written below.

## Operation
There are 2 sets of LEDs and buttons on the remote, both enabling/disabling face tracking or the flashlight & buzzer respectively. Pressing a button briefly will change the LED states indefinitely. Blue LED means that the corresponding feature is on, and red means off. When face tracking is on, the servos will move to the direction of the face, when one is detected. When face tracking is turned off, the servos won't respond to a face, and can be manually controlled with the joystick. The joystick only works when face tracking is turned off, so it cannot override the automatic face tracking. The first time the program is turned on, the joystick will not work until the turret has moved to the direction of the face at least once, meaning if you run the program with a red LED on face tracking, you need to first turn it blue and led the turret turn to your face, after which the joystick will work when the LED is red. (Technically if you hold the joystick in a certain direction for long enough, the turret should snap to one of the extremes and the joystick should work from there. Don't). Closing the Python camera window will also reset the ESP32, so the next time you run the Python program, you'll need to once again move the servos with your face before the joystick works.

When light & buzzer are turned on, the flashlight will turn on and the buzzer will play the alarm sound, when a face is detected. Additionally, the computer will play the sound effect in the given .mp3 file at most every few seconds (essentially as soon as the previous sound effect finished playing), and only whenever a face is detected after previously no face being detected. This means that when a face is constantly in the camera, the sound effect will only play once, the very first time it's detected. The sound effect can only play again if there is some period in between where no face is detected. In this mode, the brightness of the flashlight is controlled by one of the potentiometers, and the volume of the buzzer controlled by the other. The volume of the sound effect cannot be controlled by the remote, but you can just change the volume of the computer's speakers.

When light & buzzer are turned off, there will be no light or sound, and the computer won't play the sound effect.

If the remote is turned off, the default state is that both face tracking and light & buzzer are turned on, with brightness turned up to the maximum and volume moderately high.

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
                                          ┌─────────────────┐                   ┌────────────────┐
                                          │      ESP32      │                   │     Remote     │
                                          │GPIO             │      Wireless     │ Buttons        │
                                          │PWM              │◄──────────────────│ Potentiometers │
                                          │NRF24L01         │                   │ LEDs           │
                                          │Logic            │                   │ Joystick       │
                                          └─────────────────┘                   │ NRF24L01       │
                                                    │                           └────────────────┘
                                                    │
                                                    │
                                                    │ Controls a ...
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
OpenCV allows Python to control your computer's webcam with a machine learning algorithm, that is trained on data consisting of human faces, which makes it possible for the webcam to detect when a face is visible on the camera. Using a built-in function that detects the face also simultaneously returns coordinates of a rectangle drawn around it. Utilizing these coordinates as well as knowing the resolution and FOV of the camera allows us to use trigonometry to calculate the necessary angles to turn a servo motor to point in the direction of the face. To see how the relevant formulas are derived, see XXXXXXXXXXXXXX.
### Serial communication between Python and ESP32
Once the Python script has figured out what angle to turn the servo motors to, it needs to send that over to the ESP32 controlling them. This is achieved via serial communication by using a USB cable connecting the ESP32 to the computer. Using PySerial, we can transmit and receive data via the serial port, allowing the ESP32 to process the data accordingly.
### Flashlight
The flashlight in question is the unscrewed head of an old UK4xAA flashlight. Since it wants to be powered from 6V, the ESP32 controls its state as well as its brightness by driving a MOSFET gate with a PWM signal This isn't done directly, but rather by controlling an NPN's base with the GPIO pin, which then pulls the 6V power supply to the MOSFET gate, since 3V3 isn't high enough to activate it properly.
### Alarm
The alarm sound is created by driving a passive buzzer with an AC signal. In order to replicate an actual alarm sound, the frequency needs to be constantly changing over time (changing tone). In addition, the volume (square wave duty cycle) needs to also be adjustable. To achieve both of these, the ESP32 generates the according square wave manually by turning a GPIO pin high or low thousands of times per second. The formulas for calculating the shape of the square wave from frequency and duty cycle are derived in XXXXXXXXXXXX.
### Remote control
Using two NRF24L01 modules, we can make 2 microcontrollers communicate wirelessly. The remote is equipped with an Arduino Uno, which reads voltages from the remote circuit, creates a message containing the desired turret parameters, and sends them to the ESP32.
### Adjusting parameters
The remote uses 2 sets of buttons, determining whether the servos and the flashlight & buzzer are ON/OFF respectively, which can be seen visually by looking at whether the blue or red LED of the corresponding set of buttons is on. To make one of the two LEDS stay on indefinitely and turn the other off with a button press, a transistor-based SR latch is implemented. Now a temporary button press will change the state indefinitely until another button press, making the circuit remember its state without relying on software. The Arduino reads the (digital) voltage at one of the LEDS, and then knows whether to transmit ON or OFF to theESP32, determined exlusively by whether the LED is lit up or not. Brightness and volume control are implemented by reading the analog value at a potentiometer's output. The joystick module is based on two potentiometers, where turning the stick changes the values read at each output. The read values are sent as a message via the radio.
### C++ Non-blocking execution
The ESP32 needs to execute various tasks simultaneously, including but not limited to:

 - Reading serial data from Python
 - Moving servo motors
 - Driving flashlight with PWM
 - Manually writing highs and lows to a GPIO pin to drive the buzzer
 - Reading data from the remote

Particularly driving the buzzer requires strict timing, since times between each digital write are in the range of hundreds of microseconds. To make the ESP32 be able to do everything simultaneously, the program executes tasks in between each digital write, instead of simply waiting to get the timing right. To make the buzzer still sound clean, it needs to keep track of the time between the previous digital write to be able to complete other pending tasks in the meantime and make it in time to do the next digital write.

## Hardware

### Components
| Component | Quantity | Description / Comments |
|---|---:|---|
| ESP32-S3 | 1 | Main brain |
| Arduino Uno | 1 | Remote brain |
| NRF24L01 | 2 | Wireless communication |
| SG90 Servo | 2 | Turret movement |
| UK4xAA Flashlight (Head) | 1 | Illumination |
| IRLZ44N MOSFET | 1 | Flashlight switching |
| NPN Transistor | 6 | 5 x 2n2222 + 1 x S8050. SR latch & MOSFET gate switching |
| LED | 4 | 2 x Red + 2 x Blue. Visual indication of states |
| KY-006 Passive Buzzer | 1 | Alarm sound |
| KY-023 Joystick Module | 1 | Manual turret control |
| Potentiometer | 2 | User input |
| Button | 4 | State switching |
| USB Cable | 1 | ESP power supply & Serial communication |
| AA battery | 4 | Turret power supply |
| 9V battery | 1 | Remote power supply |
| Arduino power supply module | 1 | 9V -> 5V input for remote |
| Capacitor | 5 | 3 x 470u + 2 x 330u. Decoupling |
| Resistor | 18 | 4 x 100 + 10 x 1k + 2 x 330 + 1 x 220 + 1 x 10k |
| Jumper wires | Enough | Connections |
### Schematic

Turret

<img width="2000" height="1414" alt="kuva" src="https://github.com/user-attachments/assets/1fb3d836-2314-4471-b4e7-5093d3941884" />




Remote

<img width="2000" height="1414" alt="kuva" src="https://github.com/user-attachments/assets/d2be4c95-a659-4db3-b7c5-32ea3c883b2c" />


Schematics are also given in /kicad/.



## Installation & Setup
As a warning, I don't recommend trying to replicate this project. The face tracking is heavily dependent on the computer and camera you're using and the functionality depends on how the breadboard is mechanically assembled and placed. If you try to build this yourself, you'll need to modify source code and do some tinkering to make it work with your setup, as well as actually having to physically build it yourself. Preferably consider the following as a further demonstration of how it works and how I made it, rather than a set of reproducible instructions.
### Installation & Software setup
 1. Download/clone the repository and open the project directory.
 2. Install the latest version of Python and install the python libraries listed in Dependencies. 
 3. Install either Arduino IDE or VSCode with PlatformIO. Install the ESP32 board support package. Install the necessary C++ libraries listed in Dependencies. 
 4. Using your platform of choice, select the appropriate ports for the Arduino (temporary, only for uploading) and the ESP32 (permanent, needs to stay connected while using the turret). Compile and upload main.ino to the ESP32 and remote.ino to the Arduino.
 5. Once everything else is also set up, running main.py will turn on the turret. Be sure to run it from the same directory as where target-locked.mp3 is stored (/src/python/), since it won't recognize the file otherwise and return an error.
### Dependencies
Python:

 - opencv
 - pyserial
 - playsound3

C++:

 - ESP32Servo
 - RF24

Platform

 - Arduino IDE / VSCode + PlatformIO
 - ESP32 Arduino framework
### Camera setup
Unfortunately, you will need to do modifications to main.py, since the face tracking is dependant on the camera and computer you're using. 
 1. Connect the ESP32 to whichever port you use, and once connected, find the port's name (or path, if using Linux). Replace 'COM7' in main.py with your port. 
 2. Depending on which camera you're using, you may also need to input a different number for the parameter of cv2.VideoCapture(). 0 refers to the default webcam. If you're using the default webcam of the computer, you shouldn't need to change it. Otherwise, figure out what number corresponds to your desired device and change the parameter.
 3. Figure out the FOV of your camera. Personally I was never able to find any useful information so I just measured it myself. If you know yours accurately, you can simply skip the calculation and replace the values according to the instructions in main.py. Otherwise, measure the FOV yourself, also according to the instructions in main.py.
 4. Place the turret wherever you want to keep it, and measure the vertical and horizontal distances between the corresponding servos and the webcam. Replace the values for d_x and d_y in main.py with your own values. The formulas assume the turret is to the right of the camera, don't place it elsewhere.
### Building the turret on a breadboard
Before mounting the servos, it's important that they're calibrated the right way. The pan servo has to have 0 degrees all the way to the left and 180 degrees all the way to the right. Tilt has to have 0 degrees all the way up and 180 degrees all the way down. The turret needs to be physically assembled to match the assumptions required to make the face tracking work. Mount the pan servo upright, with the tilt servo laying on its side mounted on the horn of the lower servo. The flashlight will then be mounted to the horn of the tilt servo. If using duct tape, like in my setup, ideally you don't want to have any connection between the body of the servo and whatever is mounted to its horn, since that will hinder/limit the motion of whatever is mounted to the horn. When making the circuit on a breadboard, ideally you'd make it so the turret isn't tilted in any way with respect to the breadboard, so you can place the breadboard completely horizontally.

Also, when building the turret circuit on a breadboard, it's good practice to place the buzzer and its corresponding wires physically far away from the other components (particularly the radio). Otherwise it may pick up noise and the sound of the buzzer won't be as clean as desired.

<img width="576" height="550" alt="kuva" src="https://github.com/user-attachments/assets/9c225eec-6be2-4ce6-b5c9-1371407a18ec" />


More pictures of the actual turret can be found in /images/.

### Hardware setup
Power the ESP32 directly from the computer via USB cable. Connect an external 6V power supply to the power rails of the turret circuit, and an external 5V power supply to the remote circuit's power rails. In my setup, this is 4*AA batteries and a 9V battery connected to an Arduino power supply module respectively.
## License
This project is licensed under the MIT license. 
