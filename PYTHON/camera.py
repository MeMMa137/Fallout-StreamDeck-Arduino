import cv2

for i in range(10):
    camera = cv2.VideoCapture(i, cv2.CAP_DSHOW)

    if camera.isOpened():
        print(f"Camera index: {i}")
        camera.release()