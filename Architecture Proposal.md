# **Project Doomfist: Esports-Grade Wearable Controller Architecture**

## **1\. Executive Summary**

This project outlines the hardware and data architecture for a high-performance, ultra-low-latency wearable gaming controller. Designed to emulate the mechanics of the character "Doomfist," the system uses discrete body-mounted sensor nodes to translate physical arm swings into raw 1000Hz mouse aiming, and torso leans into WASD keyboard movement. The primary engineering goal is minimizing input delay to match or exceed professional gaming mice.

## **2\. Core Hardware Nodes**

### **A. The Desk Base Station (Main Brain)**

* **Microcontroller:** WeAct Studio STM32H750VBT6 (480MHz)  
  * *Role:* The central processing unit. Receives raw wireless data, integrates rotational velocity into pixel movement, applies dynamic sensitivity curves, and outputs a 1000Hz USB HID report to the PC via Full-Speed USB (12Mbps).  
* **Wireless Receiver (Fallback/Primary):** ESP32-C3 via High-Baud UART  
  * *Role:* Bypasses raw RF unreliability by utilizing ESP-NOW for native, fast error-checking and packet delivery from the body nodes directly to the STM32.

### **B. The Wearable Nodes (Left Forearm, Right Forearm, Torso)**

* **Microcontrollers:** 3x WeAct ESP32-C3 SuperMini  
  * *Role:* Lightweight localized processors that poll attached sensors and broadcast raw data bytes directly to the Desk Base Station via ESP-NOW.  
* **Power Delivery (Integrated Lithium Solution):**  
  * 1x 3.7V Lithium Polymer Battery (LiPo) \+ 1x Integrated 5V Charging & Boosting Module (per node).  
  * *Connection:* Battery connects to module B+/B- ports; Module output (5V/OUT) connects to SuperMini 5V and GND pins. The module manages both charging (via Type-C) and stable 5V voltage regulation for the ESP32.  
  * *Sensor Power:* All external sensors are powered via the 3.3V output pin on the ESP32 to prevent overvoltage damage.

## **3\. Sensor Deployment & Game Mechanics**

### **A. Aiming Engine (The Forearms)**

* **Hardware:** 2x ICM-42688-P (industry standard) Breakout Boards  
* **Protocol:** High-Speed SPI (short, shielded wiring to local ESP32)  
* **Mechanic:** Mounted on the forearms to capture stable, sweeping rotational velocity from the elbow and shoulder, filtering out micro-jitters from the hands.  
* **Software Requirement:** The STM32 base station integrates this velocity over time (dt \= 1ms) to calculate standard mouse dx/dy pixel movement, utilizing a dynamic sensitivity curve to amplify fast sweeps into flick-shots.  
* **The "Clutch" Button:** Low-profile mechanical keyboard switches (e.g., Kailh Choc) embedded in the index/middle fingers, wired up the wrist to the forearm ESP32. When held, gyro tracking pauses, allowing the user to physically reset their arm position without moving the in-game camera (solving the "mouse lift" problem).

### **B. Movement Engine (The Torso)**

* **Hardware:** 1x MPU6050 Breakout Board (Standard 6-DOF IMU)  
* **Protocol:** Standard I2C (400kHz)  
* **Mechanic:** Sits on a chest harness. Utilizes the accelerometer to constantly measure Earth's gravity vector, providing rock-solid, drift-free Pitch and Roll angles.  
* **Software Requirement:** Simple threshold logic based on accelerometer math (atan2). For example, if forward pitch exceeds 15 degrees, the STM32 outputs a 'W' keystroke. No complex Kalman filtering or Yaw tracking is required.

### **C. Abilities & Triggers**

* **Primary Actions (Left/Right Click):** Finger-mounted mechanical microswitches for zero-latency, reliable actuation.  
* **Secondary Actions (Flavor/Abilities):** 2x EMG Modules (MyoWare 2.0 or DFRobot Gravity). Mapped to less time-critical abilities to utilize muscle contraction inputs (e.g., flexing bicep to trigger a shield or block), wired via raw analog (ADC) to the forearm ESP32s.

## **4\. Communication Pipelines (Zero-Delay Routing)**

1. **Sensor to Body MCU:** SPI / I2C / ADC (Local wired)  
2. **Body MCU to Desk Receiver:** ESP-NOW 2.4GHz broadcast (\~1.0-1.5ms latency).  
3. **Desk Receiver to Main Brain:** High-Baud Hardware UART (921,600 bps) linking the receiver ESP32-C3 to the STM32H7 processing core.  
4. **Main Brain to PC:** Native USB 2.0 Full-Speed HID Class at 1000Hz polling rate.

## **5\. Bill of Materials (Shopping List)**

### **Processing & Logic**

* \[ \] **1x WeAct Studio STM32H750VBT6** (Desktop Main Brain)  
* \[ \] **4x WeAct ESP32-C3 SuperMini** (3x for Body Nodes, 1x for Desktop Receiver)

### **Motion Sensors**

* \[ \] **2x ICM-42688-P Breakout Boards** (Forearm Aiming)  
* \[ \] **1x MPU6050 Breakout Board** (Torso WASD Movement)

### **Muscle & Finger Inputs**

* \[ \] **2x EMG Sensor Kits** (e.g., DFRobot Gravity Analog EMG)  
* \[ \] **1x Pack of Disposable EMG Electrodes**  
* \[ \] **10x Kailh Choc Low-Profile Switches** (Linear "Choc Red")  
* \[ \] **10x Blank Keycaps**

### **Power Infrastructure (Integrated Lithium)**

* \[ \] **3x 3.7V LiPo Batteries** (Small capacity, e.g., 300-500mAh to keep weight low)  
* \[ \] **3x Integrated 5V Charging & Boosting Modules** (Ensure they support 3.7V input and 5V output)

### **Wearables & Wiring**

* \[ \] **1x Spool of 30 AWG Silicone Wire** (Critical for finger flexibility)  
* \[ \] **1x Pair of Fingerless Tactical Gloves**  
* \[ \] **1x Basic Action Camera Chest Strap/Harness**