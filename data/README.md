# Dataset

Se usa **cats_dataset** (Kaggle): <https://www.kaggle.com/datasets/waqi786/cats-dataset>

| Columna | Descripción |
|---------|-------------|
| Breed | Raza |
| Age (Years) | Edad en años |
| Weight (kg) | Peso en kilogramos |
| Color | Color |
| Gender | Género |

Criterios de búsqueda implementados: raza, edad, peso, color y género.

## Descarga

El archivo CSV completo **no se sube al repositorio** (el `.gitignore` excluye `data/*.csv`)

- **Enlace de descarga:** <https://drive.google.com/file/d/1Qzu7gWtNep0QOx-XE6lSxdrL8cUqFlkZ/view?usp=drive_link>
- **Nombre del archivo:** `cats_dataset.csv`
- **Tamaño aproximado:** _(completar con la salida de `ls -lh data/cats_dataset.csv`)_

### Pasos

1. Abre el enlace y descarga el archivo.
2. Guárdalo en la carpeta `data/` del repositorio con este nombre exacto:

```
data/cats_dataset.csv
```

El servidor busca ahí por defecto. Si lo guardas en otra ruta, pásala como segundo argumento: `./bin/servidor 3535 /ruta/al/archivo.csv`.

### Descarga desde la terminal (opcional)

Útil si el computador servidor no tiene navegador:

```bash
pip install gdown
gdown 1Qzu7gWtNep0QOx-XE6lSxdrL8cUqFlkZ -O data/cats_dataset.csv
```

Si falla, descarga el archivo manualmente desde el enlace.

### Verificar la descarga

```bash
ls -lh data/cats_dataset.csv     # tamaño del archivo
head -3 data/cats_dataset.csv    # debe mostrar el encabezado y dos filas
wc -l data/cats_dataset.csv      # número de líneas
```

La primera línea debe ser:

```
Breed,Age (Years),Weight (kg),Color,Gender
```
