import cv2
import math
import serial
import time
from playsound3 import playsound

ser = serial.Serial('COM7', 9600) # COM7 hardcoded, change if necessary

webcam = cv2.VideoCapture(0)  #0 -> default webcam, change if necessary

                                                          # my webcam resolution
frame_width = int(webcam.get(cv2.CAP_PROP_FRAME_WIDTH))   # 640
frame_height = int(webcam.get(cv2.CAP_PROP_FRAME_HEIGHT)) # 480
                                                          # 4 : 3 ratio on mine


# fov calculation cuz i couldn't find the official values anywhere. measurement done via the following:
# set laptop exactly 1 meter away from a wall, align the laptop parallel with the wall, so that the farthest visible point on the webcam on either side horizontally
# is exactly at the end of the wall, and measure the distance between the end of the wall and the point where the other edge of the webcam barely sees

                     # meters
distance_from_wall = 1.00
visible_width      = 1.436

# actual values in rad                                           # Deg
fov_x = 2 * math.atan(visible_width / (2 * distance_from_wall))  # 71.4
fov_y = frame_height / frame_width * fov_x                       # 53.5 

# if you know your webcam's FOV, comment out the above and uncomment the lines below, and input your own FOV values
'''
fov_x = your FOV (horizontal) here, in radians
fov_y = your FOV (vertical) here, in radians
'''
# distances from webcam to corresponding servo, meters. this is for my setup, needs to be manually measured on other setups
d_x = 0.20       # 20 cm
d_y = 0.16       # 16 cm


face_width = 0.137 # 13,7 cm, this is specifically my face width, can be changed if you want to measure your own, but the accuracy won't differ a lot. honestly don't bother

haar_face_cascade = cv2.CascadeClassifier((cv2.data.haarcascades + 'haarcascade_frontalface_default.xml'))

# takes an image from the webcam and detects/doesn't a face, returns the coordinates of the center to face_center and updates face_detected accordingly. returns the image with a rectangle drawn around the face
def detect_face(img):
    global face_center
    global face_detected
    global face_edge_R
    global face_edge_L

    face_cam = img

    rectangle = haar_face_cascade.detectMultiScale(face_cam, scaleFactor = 1.1, minNeighbors = 9, minSize = (40, 40))

    for (x, y, w, h) in rectangle:
        face_center = (x + w / 2, y + h / 2)
        cv2.rectangle(face_cam, (x, y), (x + w, y + h), (255, 255, 255), 4)
        face_edge_L = x
        face_edge_R = x + w
        if all(i > 0 for i in (x, y, w, h)):
            face_detected = True

    return face_cam


# theta is the angle between camera center line and the pixel in question
# resolution and FOV have to be in the same plane (x or y)
def find_theta(pixel, resolution, fov):
    theta = math.atan2(2 * (resolution / 2 - pixel) * math.tan(fov / 2), resolution)
    return theta

# plays a sound effect, if and only if a face is detected and if light and sound are turned on, as determined by the remote
def target_locked():
    global previous_time
    global play_target_locked

    if play_target_locked and sound_state:
        playsound('target-locked.mp3', False)
        previous_time = time.time()
        play_target_locked = False

fourcc = cv2.VideoWriter_fourcc(*'mp4v')
out = cv2.VideoWriter('output.mp4', fourcc, 20.0, (frame_width, frame_height))

# measuring time since previous time audio played to prevent overlapping
previous_time = time.time() - 8             # -8 to make sure it can play the audio as soon as the program starts
play_target_locked = True

write_zero = True 
sound_state = 1                  # similar to LB_state on the C++ code, determines whether audio is played

while True:

    face_detected = False
    ret, frame = webcam.read()

    if not ret:
        break

    frame = detect_face(frame)

    out.write(frame) 
    cv2.imshow('Camera', frame)

    # checking if the ESP has sent data, and updating sound_state accordingly
    if face_detected:

        if ser.in_waiting > 0:
            sound_state = ser.readline()[0] - 48

        target_locked()


        # face top left, both angles positive       bottom right, angles negative (in webcam view)
        # angles 0 in the middle

        # theta is the angle between the camera center line and the center of the face

        theta_x = find_theta(face_center[0], frame_width, fov_x)
        theta_y = find_theta(face_center[1], frame_height, fov_y)


        # Calculating distance from webcam to face

        theta_R = find_theta(face_edge_R, frame_width, fov_x)
        theta_L = find_theta(face_edge_L, frame_width, fov_x)

        both_left = face_edge_R - frame_width / 2 > 0 and face_edge_L - frame_width / 2 > 0
        both_right = face_edge_R - frame_width / 2 < 0 and face_edge_L - frame_width / 2 < 0

        if both_left or both_right:
            face_angle = abs(theta_R - theta_L)

        else:
            face_angle = abs(theta_R) + abs(theta_L)


        face_distance_x = face_width / (2 * math.tan(face_angle / 2))
        face_distance = face_distance_x / math.cos(abs(theta_y))
        face_distance_y = face_distance_x * math.tan(abs(theta_y))

        # Calculating angles to turn servo to

        # Horizontal, x

        triangle_opp_xy = face_distance_x * math.sin(math.pi / 2 - abs(theta_x))
        triangle_adj_x = face_distance_x * math.cos(math.pi / 2 - abs(theta_x))

        if face_center[0] > frame_width / 2:
            servo_angle_x = math.atan2(triangle_opp_xy, triangle_adj_x + d_x)

        elif triangle_adj_x < d_x:
            servo_angle_x = math.atan2(triangle_opp_xy, d_x - triangle_adj_x)

        elif triangle_adj_x > d_x:
            servo_angle_x = math.pi - math.atan2(triangle_opp_xy, triangle_adj_x - d_x)


        # Vertical, y

        triangle_adj_y = triangle_opp_xy / math.tan(math.pi / 2 - abs(theta_y))
        
        if face_center[1] < frame_height / 2:
            servo_angle_y = math.atan2(triangle_opp_xy, triangle_adj_y + d_y)

        elif triangle_adj_y < d_y:
            servo_angle_y = math.atan2(triangle_opp_xy, d_y - triangle_adj_y)

        elif triangle_adj_y > d_y:
            servo_angle_y = math.pi - math.atan2(triangle_opp_xy, triangle_adj_y - d_y)

        servo_angle_x = round(180 / math.pi * servo_angle_x)
        servo_angle_y = round(180 / math.pi * servo_angle_y)

        # figuring out whether the angles are numbers containing 1, 2 or 3
        # digits, so C++ can tell how many digits to read

        x_angle_length = len(str(servo_angle_x))
        y_angle_length = len(str(servo_angle_y))

        # bytes 1 and 2 are the amount of digits in each angle,
        # which are followed by said angles (x then y for both)
        data = f"{x_angle_length}{y_angle_length}{servo_angle_x}{servo_angle_y}\n"

        data = bytes(data, "utf-8")

        ser.write(data)
        write_zero = True                   # writing a zero to ESP whenever a face isn't detected, this initializes the process if the next iteration doesn't detect a face
                                            # making sure it only sends a zero once to prevent spam

    else:
        if write_zero:
            ser.write(b"0")                 # lets the ESP know that no face is detected
        write_zero = False
        if time.time() - previous_time > 8: # checking to see if 8 seconds have passed since the last
            play_target_locked = True       # time audio played, to prevent overlapping audio


    if cv2.waitKey(1) == ord(' '): # press space to close camera and end the program
        break


webcam.release()
out.release()
cv2.destroyAllWindows()