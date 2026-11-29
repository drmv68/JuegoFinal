import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import xml.etree.ElementTree as ElementTree
import zipfile

HUELLA_APROBADA = "d7387af585fb7a3cdfa5317259b5d43482aabf7136c8a7e5ba73b4051e7ce610"
PREFIJO = "Codigo/ScoobyDooCARTAGENA/recursos_estaticos/"
NOMBRE_QRC = PREFIJO + "recursos_graficos.qrc"
CANTIDAD_DE_RECURSOS = 106
NOMBRES_DE_ATLAS = ("scooby", "velma", "fred", "shaggy", "daphne", "cantinero", "ciudadano", "enemigos", "fantasma")

def validar(condicion, mensaje):
    if not condicion:
        raise ValueError(mensaje)

def importar(ruta, destino, verificar):
    validar(hashlib.sha256(ruta.read_bytes()).hexdigest() == HUELLA_APROBADA,
            "El ZIP no coincide con el paquete aprobado.")
    with zipfile.ZipFile(ruta) as archivo:
        validar(archivo.testzip() is None, "ZIP corrupto.")
        manifiesto = ElementTree.fromstring(archivo.read(NOMBRE_QRC))
        rutas = [elemento.text for elemento in manifiesto.iter("file")]
        validar(len(rutas) == CANTIDAD_DE_RECURSOS and len(set(rutas)) == len(rutas),
                "Cantidad de recursos inesperada.")
        archivos = {}
        for nombre in rutas:
            validar(nombre is not None, "Ruta vacia.")
            relativa = PurePosixPath(nombre)
            validar(not relativa.is_absolute() and ".." not in relativa.parts
                    and (relativa.parts[0] == "imagenes" or relativa == PurePosixPath("mapas/configuracion_visual.json")), "Ruta de recurso invalida.")
            archivos[relativa] = archivo.read(PREFIJO + nombre)
        cuadros = 0
        for nombre in NOMBRES_DE_ATLAS:
            datos = json.loads(archivos[PurePosixPath("imagenes/personajes/" + nombre + "_atlas.json")])
            validar(datos["anchoDeCuadro"] == 96 and datos["altoDeCuadro"] == 96
                    and datos["anclaje"] == {"x": 48, "y": 88}, "Anclaje o dimensiones invalidas.")
            cuadros += sum(entrada["cantidadDeCuadros"] for entrada in datos["animaciones"])
        validar(cuadros == 133, "Cantidad de cuadros incorrecta.")
        archivos[PurePosixPath("recursos_graficos.qrc")] = archivo.read(NOMBRE_QRC)
        for relativa, contenido in archivos.items():
            objetivo = destino.joinpath(*relativa.parts)
            validar(objetivo.resolve().is_relative_to(destino.resolve()), "Ruta fuera del proyecto.")
            if objetivo.exists():
                validar(objetivo.is_file() and objetivo.read_bytes() == contenido,
                        "No se sobrescribira un recurso diferente: " + str(objetivo))
        if not verificar:
            for relativa, contenido in archivos.items():
                objetivo = destino.joinpath(*relativa.parts)
                objetivo.parent.mkdir(parents=True, exist_ok=True)
                if not objetivo.exists():
                    objetivo.write_bytes(contenido)
        print(f"{len(rutas)} recursos, {len(NOMBRES_DE_ATLAS)} atlas, {cuadros} cuadros: verificados.")
        print("Solo verificacion." if verificar else "Importacion correcta. Mapas, bancos y audio intactos.")

def principal():
    argumentos = argparse.ArgumentParser(description="Importar los recursos graficos aprobados.")
    argumentos.add_argument("zip", type=Path)
    argumentos.add_argument("--verificar", action="store_true")
    opciones = argumentos.parse_args()
    destino = Path(__file__).resolve().parents[1] / "recursos_estaticos"
    try:
        importar(opciones.zip, destino, opciones.verificar)
    except (ValueError, OSError, KeyError, zipfile.BadZipFile) as error:
        raise SystemExit(str(error))

if __name__ == "__main__":
    principal()
