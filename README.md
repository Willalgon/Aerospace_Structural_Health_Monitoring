# Damage detection on a 3D printed wing using vibrations and machine learning

Giacomo Leardini, Guillermo Álvarez. AI for Predictive Maintenance, Southern Utah University.

The paper is in [paper/paper.pdf](paper/paper.pdf).

## Introduction

We chose this project because we thought it would be interesting extracting our own data better than choosing a random dataset about predictive maintenance from the internet. With the good equipment we have in the lab, we thought about producing a real situation where the vibration detection and health structural analysis would be good fit with a real and important problem. While flying a plane we could suffer different type of damages that could change the plane's vibration, causing bigger problems.

We wanted to align this project as much as possible to a real situation. It was hard to simulate a real damage condition in different cases such as the ice, because with our little 3D boeing wing, we didn't have the possibility of recreating a real structural health monitoring. Otherwise, thanks to this project, we could use an accelerometer that made us work with real sensors and moving the data to our computer using Arduino. This is interesting because we are used to extract the data online and don't touch real sensor.

Our objective was obtaining our own data and training our own models to classify our own health monitoring system without the help of any external service.

We faced big problem with data leakage. All the AI models we trained obtained a perfect classification (100% accuracy). This happened because we only had one recording of each case and every recording was very regular, so all the windows cut from the same recording looked almost the same. When windows from the same recording ended up in training and in test, the models only had to recognize the recording, not the state of the wing. We fixed it by generating 2 more measurements of each case from the real one, adding a little bit of noise for simulating real conditions, and testing every model on a measurement it had never seen.

## Setup and data

The wing is a small Boeing 737-800 wing that we designed in OpenSCAD and printed in 3D. We taped its base to the bed of a Bambu Lab printer, so the wing stands up and vibrates when the bed moves. An ADXL345 accelerometer (±2 g, 3.9 mg per bit) is taped on the tip of the wing and sends the data by I2C to an Elegoo Uno R3, that sends it to the computer by USB at 115200 baud. We get the time and the acceleration in X, Y and Z about 77 times per second. The Arduino code is in `sketch_dec4a/`.

<p align="center">
  <img src="images/setup.jpg" width="31%">
  <img src="images/ice.jpg" width="31%">
  <img src="images/crack.jpg" width="31%">
</p>

Left: the setup, with the wing on the printer bed, the sensor on the tip and the Arduino next to it. Middle: ice case. Right: the crack.

The vibration is small, you almost can't see it in our videos ([vibration_video.MOV](images/vibration_video.MOV) and [vibration_video_test.MOV](images/vibration_video_test.MOV)), but the sensor picks it up well.

We recorded 50 seconds of five cases:

| Class | Case |
|---|---|
| `no_vibration` | Sensor still, printer stopped |
| `baseline` | Healthy wing |
| `ice_vibration` | Tape wrapped around the middle of the wing to add mass |
| `one_crack` | A cut on the edge of the wing |
| `two_crack` | Two cuts |

Since we could only record each case once, measurements 2 and 3 of each vibration case (`*_2.csv` and `*_3.csv`) are generated from the real one with `src/generate_measurements.ipynb`. We changed a bit the speed, the amplitude and the direction of the vibration and added some noise and random hits, like if we repeated the test. They keep the same frequencies as the real recording, but they come from it, so they are not the same as doing the test again.

## Exploratory data analysis

These plots come from `EDA/EDA.ipynb` and `EDA/magnitude.ipynb` and use the real recording of each case.

The Arduino code waits 10 ms between readings, but reading the sensor and sending the line takes longer, so the real time between samples is 12, 13 or 14 ms. That gives about 77 Hz instead of 100 Hz, and the highest frequency we can see is about 38.5 Hz.

![Time between samples](images/eda/sampling_interval.png)

The 50 seconds of each case in X, Y and Z. With no vibration the three axes are flat and only show gravity, split between the axes because the sensor is a bit tilted on the wing. The vibration is very regular during the whole recording, which is why the windows of the same recording look so similar.

![Acceleration in X, Y and Z](images/eda/acceleration_xyz.png)

The first 5 seconds, where you can see the shape of the signal:

![First 5 seconds](images/eda/acceleration_xyz_zoom.png)

Total magnitude of the acceleration and the dynamic magnitude, which is the magnitude after removing the mean of each axis (gravity):

![Total and dynamic magnitude](images/eda/magnitude_total_vs_dynamic.png)

The magnitude alone, for the whole recording and for the first 5 seconds:

![Acceleration magnitude](images/eda/magnitude.png)

![Acceleration magnitude, first 5 seconds](images/eda/magnitude_zoom.png)

Boxplots of each axis and of the dynamic magnitude. Ice has the widest range and the cases with cracks vibrate less than the healthy wing:

![Boxplots per axis](images/eda/boxplots_axes.png)

![Boxplot of the magnitude](images/eda/boxplot_magnitude.png)

Distribution of the dynamic magnitude and of the total magnitude. In the total magnitude the no vibration case is a narrow peak at 1 g:

![Histogram of the dynamic magnitude](images/eda/histogram_dynamic_magnitude.png)

![Histogram of the magnitude](images/eda/histogram_magnitude.png)

FFT of each axis. All the vibration cases have the main peak at about 22.2 Hz, with smaller peaks around 2.7 Hz and 30 Hz:

![FFT of each axis](images/eda/fft_axes.png)

FFT of the magnitude. The magnitude is not a linear combination of the axes, so its peaks move, and the biggest one is around 32.5 Hz:

![FFT of the magnitude](images/eda/fft_magnitude.png)

## Models

We cut every measurement in windows of 128 samples (about 1.7 s) with no overlap. The first measurement is used for training, the second one for validation and the third one for test, so the test is always a measurement the model has never seen. The no vibration case only has one recording, so we split it in time (70%, 15%, 15%). We trained three models:

- A 1D CNN that takes the raw signal (X, Y, Z and magnitude), with two convolutional layers and early stopping ([models/deep_nn.ipynb](models/deep_nn.ipynb)).
- An SVM with RBF kernel that uses 11 simple features of each window: RMS and peak to peak of each channel and the correlation between axes ([models/svm.ipynb](models/svm.ipynb)).
- An Isolation Forest trained only with the healthy wing, to detect anything that is not normal ([models/isolation_forest.ipynb](models/isolation_forest.ipynb)).

## Results

Test accuracy depending on how we split the data:

| Model | Random split | Split in time | New measurement in test |
|---|---|---|---|
| 1D CNN | 100% | 100% | 91.9% |
| SVM (RBF) | 98.3% | 100% | 89.5% |
| Isolation Forest | | | 96.0% |

If windows of the same measurement are in training and test (split at random or in time), the models get almost 100%. When we test on a new measurement, the CNN gets 91.9% and the SVM 89.5%. The CNN mostly mixes up ice with the healthy wing and one crack with ice. The SVM is better on those, but it thinks 9 of the 30 two cracks windows are healthy. Both always detect when the sensor is still. The Isolation Forest finds 93 of the 94 damaged windows and gives 4 false alarms out of 30 healthy ones.

Test results of each model. Precision, recall and F1 are averaged over the classes; for the Isolation Forest the classes are healthy and damaged.

| Model | Accuracy | Precision | Recall | F1 |
|---|---|---|---|---|
| 1D CNN | 91.9% | 0.937 | 0.932 | 0.933 |
| SVM (RBF) | 89.5% | 0.936 | 0.913 | 0.914 |
| Isolation Forest | 96.0% | 0.961 | 0.928 | 0.943 |

## Conclusions

We built a cheap test bench with a 3D printed wing, a printer and an accelerometer, and we trained three models that classify the state of the wing with around 90% accuracy. The most important thing we learned is that 100% was not real: we had to test on a different measurement to get honest results since we are working with time-series data and we cannot use each time-period as a sample. The Isolation Forest looks the most useful for maintenance, because it only needs data from the healthy wing. The next step would be recording more real tests on different days and with a higher sampling rate.

## Repository

```text
data/
  raw/          sensor CSV files (Time_ms, Acc_X, Acc_Y, Acc_Z, Label)
  processed/    the same files with the Acc_Magnitude column
src/            serial acquisition notebooks, generate_measurements and magnitude
EDA/            exploratory data analysis
models/         1D CNN, SVM and Isolation Forest
images/         photos, videos and EDA plots
paper/          paper (LaTeX and PDF)
sketch_dec4a/   Arduino code
```

To run it you need Python 3.10 with `numpy pandas scipy scikit-learn torch matplotlib seaborn pyserial`:

1. `src/generate_measurements.ipynb` creates measurements 2 and 3 in `data/raw`.
2. `src/magnitude.ipynb` adds the magnitude and saves the files in `data/processed`.
3. The notebooks in `models/` train and test each model.

The acquisition notebooks (`src/*_vibration.ipynb`) are only needed to record new data with the sensor connected.
