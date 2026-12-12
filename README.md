# ESP32_csi_situation_wifi_sensing
# ESP32 Wi-Fi CSI Situation Sensing
A Wi-Fi Channel State Information (CSI) situation sensing project on ESP32 that analyzes wave variations over time from CSI data exchanged between the ESP32 and a Wi-Fi router to classify three states—**no human present**, standing, and walking—achieving an error rate of under 10% across tests conducted at a 3-meter range, with standalone on-device inference without requiring a laptop connection.

> Operational, Testing & Measurement Notes:
> - Test Range & Target States: Evaluated at a 3-meter distance across three states: no human, standing, and walking, with a reported error rate below 10%.
> - Post-Power-Cycle Wait (~5 Minutes): After every power disconnection and reconnection, allow around 5 minutes before relying on detections so the system/environment settles and operates reliably.
> - Custom / Non-Standard Variance Scale: Variance and feature calculations in this implementation use a custom, empirical/non-standard scale rather than calibrated physical measurement units.

## Pipeline & File Overview

- **esp_collectdata.ino** — Runs on the ESP32 to capture raw CSI data from packets/traffic exchanged between the ESP32 and the Wi-Fi router.
- **python_collectdata.py** — Collects the CSI data received from the ESP32 and logs it into .csv files for dataset preparation.
- **python_librarymaker.py** — Processes the collected dataset and generates a C header file (<CSI_Classifiers>.h / csi...) containing the classification logic/parameters for embedded execution.
- **esp_main_code.ino** — Standalone firmware on the ESP32 that includes the generated C header, tracks wave variations over time, and performs real-time classification (**no human**, standing, walking) directly on-device without a laptop connection.
- **<generated_header>.h (csi...)** — Auto-generated C header file produced by python_librarymaker.py and included by esp_main_code.ino *(replace/match exact filename used in #include)*.
- **project_test_video.mp4** — Demonstration recording of the system test/behavior.

## Repository Contents

`text
├── esp_collectdata.ino       # Raw CSI capture from ESP32 <-> router exchanges
├── python_collectdata.py     # Serial/data logging into CSV datasets
├── python_librarymaker.py    # Generates standalone C header classifier
├── esp_main_code.ino         # Standalone on-device inference on ESP32
├── <csi_header>.h            # Generated C header file (match #include name)
├── project_test_video.mp4    # Project test / demo video
└── README.md
##Workflow
​1. **Capture & Log CSI Data: Flash esp_collectdata.ino to the ESP32 (with router communication active) and run python_collectdata.py to record samples into CSV files.
​2. **Generate C Header: Run python_librarymaker.py on your collected data to generate the C header file (csi...) and compute the custom variance-based features/thresholds.
​3. **Standalone Deployment: Include the generated header in esp_main_code.ino, flash it to the ESP32, disconnect from the laptop as needed, and wait ~5 minutes after a power cycle for stable operation.
​##Author
​Mahyar Heydary — Embedded Systems, Edge AI & Digital RTL Design
GitHub: github.com/mmahyarheydary
