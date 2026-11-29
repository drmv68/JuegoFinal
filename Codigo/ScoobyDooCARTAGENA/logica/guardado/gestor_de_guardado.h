#ifndef GESTOR_DE_GUARDADO_H
#define GESTOR_DE_GUARDADO_H

#include <QString>
#include "perfil.h"

class GestorDeGuardado final {
public:
    void inicializarRutasEnElDirectorioDelSistema();
    void inicializarRutasEnDirectorio(const QString& directorio);
    void cargarPerfilDesdeDisco(PerfilDeUsuario& perfilDestino);
    void guardarPerfilEnDisco(const PerfilDeUsuario& perfilActual);
    bool recuperarPerfilDesdeElRespaldo(PerfilDeUsuario& perfilDestino);

private:
    static constexpr qsizetype longitudMaximaDelNombre = 80;
    static constexpr qint64 tamanoMaximoDelArchivo = 8192;
    QString rutaDelArchivoPrincipalDePerfiles;
    QString rutaDelArchivoDeRespaldo;
    PerfilDeUsuario leerPerfil(const QString& ruta) const;
    QByteArray serializarPerfil(const PerfilDeUsuario& perfil) const;
    void escribirArchivoAtomico(const QString& ruta, const QByteArray& contenido) const;
};

#endif
