# Monitorización de la salud estructural de un ala impresa en 3D

Clasificamos el estado estructural de un ala de avión impresa en 3D a partir de su vibración. El ala va pegada a la cama de una impresora 3D Bambu Lab, que hace de excitador, y un acelerómetro ADXL345 en la punta del ala mide la aceleración en tres ejes. El artículo completo está en [paper/paper.pdf](paper/paper.pdf).

## Montaje

ADXL345 (I2C, ±2 g, 3,9 mg/LSB) conectado a una Elegoo Uno R3, que envía `Time_ms, Acc_X, Acc_Y, Acc_Z` por USB a 115200 baudios. El firmware está en `sketch_dec4a/`. La frecuencia de muestreo real es de unos 77 Hz (un dato cada 12 a 14 ms).

## Datos

Cinco condiciones, 50 s cada una:

| Clase | Condición |
|---|---|
| `no_vibration` | Sensor en reposo (ruido del sensor y gravedad) |
| `baseline` | Ala sana vibrando |
| `ice_vibration` | Masa añadida para simular hielo |
| `one_crack` | Ala con una grieta |
| `two_crack` | Ala con dos grietas |

Solo hay una medición real por condición. Las mediciones 2 y 3 de cada caso con vibración (`*_2.csv`, `*_3.csv`) son sintéticas: se generan a partir de la real con `src/generate_measurements.ipynb`, variando ligeramente velocidad, amplitud y dirección de la vibración y añadiendo ruido.

## Estructura

```text
data/
  raw/          CSV del sensor (reales y generados)
  processed/    los mismos CSV con la columna Acc_Magnitude
src/            adquisición por puerto serie, generación de mediciones y cálculo de la magnitud
EDA/            análisis exploratorio
images/         fotos y vídeos del montaje
models/         CNN 1D (deep_nn), SVM y Isolation Forest
paper/          artículo final (LaTeX y PDF)
sketch_dec4a/   firmware de Arduino
```

## Cómo ejecutarlo

Con Python 3.10 y `numpy pandas scipy scikit-learn torch matplotlib seaborn pyserial`:

1. `src/generate_measurements.ipynb` crea las mediciones 2 y 3 en `data/raw`.
2. `src/magnitude.ipynb` añade la magnitud y guarda los CSV en `data/processed`.
3. Los notebooks de `models/` entrenan y evalúan cada modelo.

Los notebooks de adquisición (`src/*_vibration.ipynb`) solo hacen falta para grabar datos nuevos con el sensor conectado.

## Resultados

Ventanas de 128 muestras sin solapamiento. La medición 1 se usa para entrenar, la 2 para validar y la 3 para test, de modo que el test siempre es una medición que el modelo no ha visto.

| Modelo | Tarea | Accuracy en test |
|---|---|---|
| CNN 1D | Clasificación de las 5 clases | 91,9 % |
| SVM (kernel RBF) | Clasificación de las 5 clases | 89,5 % |
| Isolation Forest | Sana frente a anómala | 96,0 % |

Si las ventanas de una misma medición se reparten entre entrenamiento y test, la CNN llega al 100 % y el SVM al 98 a 100 %. Esa cifra es optimista porque el modelo ya ha visto la medición que evalúa.
