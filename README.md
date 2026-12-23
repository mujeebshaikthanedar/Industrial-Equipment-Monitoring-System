# Industrial Equipment Monitoring System

## Project Overview

I developed this project to simulate an industrial equipment monitoring system using Arduino and different sensors.

The system monitors the temperature and vibration of a machine. Based on the sensor readings, it identifies whether the machine is operating normally or showing warning and critical conditions.

It also provides visual and audio alerts and tracks machine runtime and fault events.

## Components Used

- Arduino Uno
- DS18B20 Temperature Sensor
- MPU6050 Accelerometer
- 16x2 I2C LCD Display
- RGB LED
- Buzzer
- Resistors

## Software and Tools

- Wokwi Simulator
- Arduino C++
- Embedded Systems Programming

## Main Features

1. Temperature monitoring using the DS18B20 sensor.
2. Vibration monitoring using the MPU6050 sensor.
3. RMS-based vibration calculation.
4. Real-time machine condition monitoring.
5. Four operating conditions:
   - Normal
   - Warning
   - Critical
   - Sensor Fault
6. RGB LED indication for different machine conditions.
7. Buzzer alerts for critical conditions and sensor faults.
8. Machine runtime tracking.
9. Fault event counting.
10. Maintenance alert after three recorded fault events.
11. Storage of the last five fault events during simulation.

## Working Principle

The DS18B20 sensor measures machine temperature, while the MPU6050 measures acceleration along three axes.

The Arduino processes the sensor readings and calculates the RMS vibration value.

Based on predefined thresholds, the system determines the machine's operating condition.

The RGB LED, buzzer and LCD provide corresponding indications. The system also tracks runtime and records fault events.

## Machine Status Indication

| Condition            | RGB LED                      | Buzzer |
| -------------------- | ---------------------------- | ------ |
| Normal               | Green                        | OFF    |
| Warning              | Yellow                       | OFF    |
| Critical             | Red                          | ON     |
| Sensor Fault         | Purple                       | ON     |
| Maintenance Required | Blue (when otherwise normal) | OFF    |

## Simulation

The complete circuit and program were developed and tested using Wokwi.

The project demonstrates sensor interfacing, embedded programming, condition monitoring and alert generation in a simulated environment.

## Future Improvements

- Add wireless monitoring using ESP32.
- Store fault records permanently.
- Develop a remote monitoring dashboard.
- Improve vibration analysis using more advanced signal processing.
- Test the system with actual industrial equipment.

## Project Type

Embedded Systems | Industrial Monitoring | Sensor Interfacing | Arduino Simulation
## author 
SWHAIK THANEDAR MUJEEB
