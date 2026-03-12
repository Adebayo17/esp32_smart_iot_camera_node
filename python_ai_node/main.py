import cv2

# ===========================================================================
# @file: main.py
# @brief: AI Face Detection processing node for ESP32-S3 MJPEG stream.
# ===========================================================================

# URL of the ESP32-S3 MJPEG stream.
# WARINING: Replace with the actual IP address of your ESP32-S3 device on the local network.
STREAM_URL = "http://192.168.1.40/stream"

def main():
    print("[SYSTEM] Starting AI Face Detection Node...")
    print(f"[SYSTEM] Connecting to video stream at: {STREAM_URL}")
    
    # 1. Initiate video capture from the MJPEG stream.
    cap = cv2.VideoCapture(STREAM_URL)
    if not cap.isOpened():
        print("[ERROR] Unable to open video stream. Check the URL and network connection.")
        return
    
    # 2. Load the pre-trained Haar Cascade classifier for face detection.
    # cv2.data.haarcascades points to the default OpenCV model directory.
    face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + 'haarcascade_frontalface_default.xml')
    if face_cascade.empty():
        print("[ERROR] Failed to load Haar Cascade classifier. Check OpenCV installation.")
        return
    
    print("[SYSTEM] Connection successful. Starting video processing loop. Press 'q' in the video window to exit.")
    
    # 3. Main processing loop to read frames, detect faces, and display results.
    while True:
        # Read a frame from the video stream.
        ret, frame = cap.read()
        if not ret:
            print("[ERROR] Failed to read frame from ESP32-S3 stream. Check the stream URL and network connection.")
            break
        
        
        # 4. Image processing
        # Convert the frame to grayscale (Haar Cascades evaluate contrast, not color).
        gray_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        
        # Detect faces in the grayscale image.
        # scaleFactor=1.1: Image size is reduced by 10% at each image scale.
        # minNeighbors=5: Defines how many objects are detected near the current one before it is declared a face.
        faces = face_cascade.detectMultiScale(gray_frame, scaleFactor=1.1, minNeighbors=5)
        
        # 5. Draw rectangles around detected faces in the original color frame.
        for (x, y, w, h) in faces:
            # Draw a blue rectangle around each detected face. Thickness of 2 pixels.
            # (image, start_point, end_point, color, thickness)
            cv2.rectangle(frame, (x, y), (x + w, y + h), (255, 0, 0), 2)
            
            # Add a text label above the rectangle to indicate "Face Detected".
            cv2.putText(frame, 'Face Detected', (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 
                        0.5, (255, 0, 0), 1, cv2.LINE_AA)
        
        # 6. Display the processed video feed with detected faces.
        cv2.imshow('AI Face Detection - ESP32-S3 Stream', frame)
        
        # 7. Exit the loop if 'q' is pressed (wait 1ms per frame).
        if cv2.waitKey(1) & 0xFF == ord('q'):
            print("[SYSTEM] Exiting video processing loop.")
            break
    
    # Clean up and release hardware/network resources.
    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()