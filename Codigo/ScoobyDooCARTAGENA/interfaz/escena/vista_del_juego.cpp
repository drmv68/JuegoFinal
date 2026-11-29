#include "vista_del_juego.h"
#include "juego/controlador_del_juego.h"
#include <QPainter>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>
#include <cmath>

namespace {
constexpr double semiancho=ProyeccionIsometrica::anchoDelRomboEnPixeles/2.0;
constexpr double semialto=ProyeccionIsometrica::altoDelRomboEnPixeles/2.0;
const QColor colorSuelo(171,137,91),colorAdoquin(142,136,118),colorAgua(41,85,113),colorPared(127,105,78);
const QColor colorArbusto(67,112,60),colorScooby(181,116,49),colorAmigo(82,155,192),colorGuardia(180,76,58),colorFantasma(228,228,218);
}

VistaDelJuego::VistaDelJuego(QWidget* padre):QWidget(padre)
{
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    listaDeElementosVisibles.reserve(capacidadDeDibujo);
    decoracionesDelNivel.reserve(capacidadDeDecoraciones);
    precargarArquitectura();
    precargarTexturas();
    temporizadorVisual.setInterval(intervaloVisualEnMilisegundos);
    connect(&temporizadorVisual,&QTimer::timeout,this,[this]{
        update();
        if (!simulacionActiva && !efectos.hayEfectosActivos()) temporizadorVisual.stop();
    });
}

void VistaDelJuego::precargarTexturas()
{
    animador.precargarYRecortarHojasDeSprites();
    const QString raiz=QStringLiteral(":/recursos_estaticos/imagenes/");
    const QString terreno=raiz+QStringLiteral("terreno/");
    suelo.load(terreno+QStringLiteral("suelo.png"));
    adoquin.load(terreno+QStringLiteral("adoquin.png"));
    agua.load(terreno+QStringLiteral("agua.png"));
    pared.load(terreno+QStringLiteral("pared.png"));
    arbusto.load(terreno+QStringLiteral("arbusto.png"));
    for (int indice=0; indice<cantidadDeVariantesDePared; ++indice)
        paredesModulares[indice].load(terreno+QStringLiteral("modulares/pared_%1.png").arg(indice,2,10,QLatin1Char('0')));
    const QString objetos=raiz+QStringLiteral("objetos/");
    const std::array<QString,9> rutas{
        QStringLiteral("pistas/pista_de_lugar.png"),QStringLiteral("evidencias/boton_dorado.png"),
        QStringLiteral("marcas/marca_tierra_removida.png"),QStringLiteral("comodines/provision_emparedado.png"),
        QStringLiteral("comodines/fruta_sprint_infinito.png"),QStringLiteral("comodines/gema_intercambio.png"),
        QStringLiteral("comodines/reloj_tiempo_extra.png"),QStringLiteral("fisicas/lampara_pendular.png"),
        QStringLiteral("fisicas/bala_de_canon.png")};
    for (std::size_t indice=0; indice<rutas.size(); ++indice) texturasDeObjeto[indice].load(objetos+rutas[indice]);
    const std::array<QString,5> evidencias{QStringLiteral("boton_dorado"),QStringLiteral("pluma_con_tinta"),
        QStringLiteral("frasco_de_botica"),QStringLiteral("cera_de_vela"),QStringLiteral("polvora")};
    for (std::size_t indice=0; indice<evidencias.size(); ++indice)
        texturasDeEvidencia[indice].load(objetos+QStringLiteral("evidencias/")+evidencias[indice]+QStringLiteral(".png"));
    const QString iconos=raiz+QStringLiteral("interfaz/iconos/");
    iconosDeEstado[1].load(iconos+QStringLiteral("interrogacion.png"));
    iconosDeEstado[2].load(iconos+QStringLiteral("exclamacion.png"));
    iconosDeEstado[3].load(iconos+QStringLiteral("aura_furia.png"));
    const std::array<QString,4> trampas{QStringLiteral("jaula_activada"),QStringLiteral("red_activada"),
        QStringLiteral("cepo_activado"),QStringLiteral("cajon_activado")};
    for (std::size_t indice=0; indice<trampas.size(); ++indice)
        trampasActivadas[indice].load(objetos+QStringLiteral("trampas/")+trampas[indice]+QStringLiteral(".png"));
    soportePendulo.load(objetos+QStringLiteral("fisicas/soporte_pendulo.png"));
    canon.load(objetos+QStringLiteral("fisicas/canon_colonial.png"));
}

bool VistaDelJuego::tieneRecursosGraficos() const
{
    for (std::size_t indice=0;indice<static_cast<std::size_t>(FamiliaDeSprite::Cantidad);++indice)
        if (!animador.tieneAtlas(static_cast<FamiliaDeSprite>(indice))) return false;
    const auto existe=[](const QPixmap& textura){return !textura.isNull();};
    return !configuracionVisual.isEmpty()
        && std::all_of(texturasDeArquitectura.cbegin(),texturasDeArquitectura.cend(),[](const auto& textura){return !textura.imagen.isNull();})
        && existe(suelo) && existe(adoquin) && existe(agua) && existe(pared) && existe(arbusto)
        && existe(soportePendulo) && existe(canon)
        && std::all_of(paredesModulares.cbegin(),paredesModulares.cend(),existe)
        && std::all_of(texturasDeObjeto.cbegin(),texturasDeObjeto.cend(),existe)
        && std::all_of(texturasDeEvidencia.cbegin(),texturasDeEvidencia.cend(),existe)
        && std::all_of(iconosDeEstado.cbegin()+1,iconosDeEstado.cend(),existe)
        && std::all_of(trampasActivadas.cbegin(),trampasActivadas.cend(),existe);
}

void VistaDelJuego::establecerControlador(const ControladorDelJuego* controlador)
{
    controladorObservado=controlador;
}

void VistaDelJuego::cargarNivelVisual(int numeroDeNivel)
{
    nivelActual=numeroDeNivel;
    cacheDeTerreno.clear();
    decoracionesDelNivel.clear();
    if (!controladorObservado || !controladorObservado->obtenerMapa() || !controladorObservado->obtenerScooby()) return;
    const auto& mapa=*controladorObservado->obtenerMapa();
    const auto& scooby=*controladorObservado->obtenerScooby();
    prepararDecoracionesDelNivel(mapa);
    centroFijo=QPointF(scooby.obtenerPosicionX()-3.0,scooby.obtenerPosicionY()-4.0);
    cacheDeTerreno.resize(static_cast<std::size_t>(mapa.obtenerAnchoEnCasillas())*mapa.obtenerAltoEnCasillas());
    const auto esPared=[&mapa](int x,int y){return mapa.esCasillaValida(x,y)&&mapa.obtenerCasilla(x,y).terreno==TipoDeTerreno::ParedSolida;};
    for (int fila=0; fila<mapa.obtenerAltoEnCasillas(); ++fila)
        for (int columna=0; columna<mapa.obtenerAnchoEnCasillas(); ++columna) {
            const auto casilla=mapa.obtenerCasilla(columna,fila);
            auto& visual=cacheDeTerreno[static_cast<std::size_t>(fila)*mapa.obtenerAnchoEnCasillas()+columna];
            if (casilla.terreno==TipoDeTerreno::ParedSolida) {
                const unsigned int mascara=static_cast<unsigned int>(esPared(columna-1,fila))
                    |(static_cast<unsigned int>(esPared(columna+1,fila))<<1)
                    |(static_cast<unsigned int>(esPared(columna,fila-1))<<2)
                    |(static_cast<unsigned int>(esPared(columna,fila+1))<<3);
                visual.texturaElevada=paredesModulares[mascara].isNull()?&pared:&paredesModulares[mascara];
                visual.anclaje=QPointF(semiancho,visual.texturaElevada==&pared?anclajeVerticalDeTerrenoElevado:anclajeVerticalDeParedModular);
            } else if (casilla.esArbustoParaOcultarse) {
                visual.texturaElevada=&arbusto;
                visual.anclaje=QPointF(32.0,72.0);
            }
        }
    update();
}

void VistaDelJuego::establecerActividad(bool activa)
{
    simulacionActiva=activa;
    if (activa && !temporizadorVisual.isActive()) temporizadorVisual.start();
    else if (!activa && !efectos.hayEfectosActivos()) temporizadorVisual.stop();
    update();
}

void VistaDelJuego::activarTemblor()
{
    efectos.iniciarTemblor();
    if (!temporizadorVisual.isActive()) temporizadorVisual.start();
}

void VistaDelJuego::activarTransicion()
{
    efectos.iniciarTransicion();
    if (!temporizadorVisual.isActive()) temporizadorVisual.start();
}

void VistaDelJuego::actualizarPosicionDeCamara()
{
    const auto& mapa=*controladorObservado->obtenerMapa();
    const auto& scooby=*controladorObservado->obtenerScooby();
    const QPointF centro=nivelActual==1?centroFijo:QPointF(scooby.obtenerPosicionX(),scooby.obtenerPosicionY());
    proyeccion.establecerOrigen(QPointF());
    const auto centroProyectado=proyeccion.proyectar(centro.x(),centro.y());
    proyeccion.establecerOrigen(QPointF(width()*mitad,height()*mitad)-centroProyectado+efectos.obtenerDesplazamiento());
    const int columna=static_cast<int>(std::floor(centro.x()));
    const int fila=static_cast<int>(std::floor(centro.y()));
    primeraColumna=std::max(0,columna-alcanceHorizontalDeCamara);
    ultimaColumna=std::min(mapa.obtenerAnchoEnCasillas()-1,columna+alcanceHorizontalDeCamara);
    primeraFila=std::max(0,fila-alcanceVerticalDeCamara);
    ultimaFila=std::min(mapa.obtenerAltoEnCasillas()-1,fila+alcanceVerticalDeCamara);
}

bool VistaDelJuego::posicionVisible(double x,double y) const
{
    return x>=primeraColumna && x<ultimaColumna+1 && y>=primeraFila && y<ultimaFila+1;
}

void VistaDelJuego::pintarTextura(QPainter& pintor,const QPixmap& textura,QPointF posicion,QPointF anclaje,double escala)
{
    if (textura.isNull()) return;
    const auto tamano=textura.deviceIndependentSize();
    pintor.drawPixmap(QRectF(posicion-anclaje*escala,tamano*escala),textura,QRectF(textura.rect()));
}

void VistaDelJuego::pintarSueloYCapasDeBloqueo(QPainter& pintor)
{
    const auto& mapa=*controladorObservado->obtenerMapa();
    pintor.setPen(Qt::NoPen);
    const QColor velo(70,75,85,145);
    for (int fila=primeraFila; fila<=ultimaFila; ++fila)
        for (int columna=primeraColumna; columna<=ultimaColumna; ++columna) {
            const auto casilla=mapa.obtenerCasilla(columna,fila);
            const auto centro=proyeccion.proyectar(columna+mitad,fila+mitad);
            const QPointF vertices[4]={centro+QPointF(0,-semialto),centro+QPointF(semiancho,0),
                centro+QPointF(0,semialto),centro+QPointF(-semiancho,0)};
            const QPixmap* textura=&suelo;
            QColor color=colorSuelo;
            if (casilla.terreno==TipoDeTerreno::CaminoDeAdoquin) {textura=&adoquin;color=colorAdoquin;}
            else if (casilla.terreno==TipoDeTerreno::AguaMuralla) {textura=&agua;color=colorAgua;}
            if (textura->isNull()) {pintor.setBrush(color);pintor.drawPolygon(vertices,4);}
            else pintarTextura(pintor,*textura,centro,QPointF(semiancho,semialto));
            if (casilla.tienePasoBloqueado) {pintor.setBrush(velo);pintor.drawPolygon(vertices,4);}
        }
}

void VistaDelJuego::pintarAdvertenciasDeCanonesYTrampa(QPainter& pintor)
{
    pintor.setPen(Qt::NoPen);
    for (const auto& objeto : controladorObservado->obtenerObjetos()) {
        if (!objeto->obtenerEstaActivo() || objeto->obtenerCategoria()!=CategoriaDeObjeto::BalaDeCanon) continue;
        const auto impacto=objeto->obtenerPuntoDeImpactoPrevisto();
        if (!posicionVisible(impacto.posicionX,impacto.posicionY)) continue;
        pintor.setBrush(QColor(215,45,35,105));
        pintor.drawEllipse(proyeccion.proyectar(impacto.posicionX,impacto.posicionY),semiancho*radioDeImpacto,semialto*radioDeImpacto);
    }
    const auto* trampa=controladorObservado->obtenerTrampa();
    const auto* caso=controladorObservado->obtenerCaso();
    if (!trampa || !caso || !caso->estaTrampaListaParaSerArmada() || !posicionVisible(trampa->obtenerPosicionX(),trampa->obtenerPosicionY())) return;
    const double x=trampa->obtenerPosicionX(),y=trampa->obtenerPosicionY(),r=Trampa::mitadDelLadoDeLaZonaEnCasillas;
    const QPointF vertices[4]={proyeccion.proyectar(x-r,y-r),proyeccion.proyectar(x+r,y-r),
        proyeccion.proyectar(x+r,y+r),proyeccion.proyectar(x-r,y+r)};
    pintor.setBrush(QColor(215,155,48,65));
    pintor.drawPolygon(vertices,4);
    if (trampa->obtenerEstadoActual()==EstadoDeLaTrampa::OcultaSinArmar && trampa->obtenerProgresoDeArmadoNormalizado()>0.0) {
        const auto centro=proyeccion.proyectar(x,y);
        constexpr double ancho=64.0,alto=6.0;
        pintor.setBrush(QColor(25,22,18));
        pintor.drawRect(QRectF(centro.x()-ancho/2,centro.y()-20,ancho,alto));
        pintor.setBrush(QColor(239,192,71));
        pintor.drawRect(QRectF(centro.x()-ancho/2,centro.y()-20,ancho*trampa->obtenerProgresoDeArmadoNormalizado(),alto));
    }
}

void VistaDelJuego::agregarElemento(ElementoVisualOrdenable elemento)
{
    if (listaDeElementosVisibles.size()<listaDeElementosVisibles.capacity())
        listaDeElementosVisibles.push_back(std::move(elemento));
}

void VistaDelJuego::recolectarYOrdenarElementosVisibles()
{
    listaDeElementosVisibles.clear();
    const auto& mapa=*controladorObservado->obtenerMapa();
    for (int fila=primeraFila; fila<=ultimaFila; ++fila)
        for (int columna=primeraColumna; columna<=ultimaColumna; ++columna) {
            const auto indice=static_cast<std::size_t>(fila)*mapa.obtenerAnchoEnCasillas()+columna;
            if (indice>=cacheDeTerreno.size()) continue;
            const auto& visual=cacheDeTerreno[indice];
            if (!visual.texturaElevada) continue;
            agregarElemento({columna+fila+1.0,proyeccion.proyectar(columna+mitad,fila+mitad),
                visual.texturaElevada,visual.anclaje,1.0,1.0,visual.texturaElevada==&arbusto?colorArbusto:colorPared});
        }
    for (const auto& decoracion : decoracionesDelNivel) {
        const double x=decoracion.casilla.columna+mitad,y=decoracion.casilla.fila+mitad;
        if (!posicionVisible(x,y)) continue;
        agregarElemento({x+y,proyeccion.proyectar(x,y),&decoracion.textura->imagen,
            decoracion.textura->anclaje,decoracion.escala,1.0,colorPared});
    }
    const QPointF anclajePersonaje(AnimadorDeSprites::anclajeX,AnimadorDeSprites::anclajeY);
    const auto& scooby=*controladorObservado->obtenerScooby();
    const auto& cuadroScooby=animador.obtenerCuadroActualDeScooby(scooby.obtenerDireccionMirada(),scooby.obtenerEstaCaminando(),
        scooby.obtenerEstaEnSprint(),scooby.obtenerTiempoDeAnimacion());
    agregarElemento({scooby.calcularOrdenDeDibujo(),proyeccion.proyectar(scooby.obtenerPosicionX(),scooby.obtenerPosicionY()),
        &cuadroScooby,anclajePersonaje,1.0,scooby.obtenerOpacidadVisual(),colorScooby,IconoSobreLaCabeza::Ninguno,scooby.obtenerNumeroDeSerie()});
    for (const auto& personaje : controladorObservado->obtenerPersonajes()) {
        if (!personaje->obtenerEsVisible() || !posicionVisible(personaje->obtenerPosicionX(),personaje->obtenerPosicionY())) continue;
        const auto rol=personaje->obtenerRol();
        const auto& cuadro=animador.obtenerCuadroActualDePersonaje(rol,personaje->obtenerDireccionMirada(),
            personaje->obtenerEstaCaminando(),false,personaje->obtenerTiempoDeAnimacion(),personaje->obtenerClaveDeDialogo()==QLatin1String("CANTINERO"));
        const QColor color=rol==TipoRolDelPersonaje::VillanoFantasma?colorFantasma:
            (rol==TipoRolDelPersonaje::SecuazVigilante || rol==TipoRolDelPersonaje::CentinelaAlmacen)?colorGuardia:colorAmigo;
        agregarElemento({personaje->calcularOrdenDeDibujo(),proyeccion.proyectar(personaje->obtenerPosicionX(),personaje->obtenerPosicionY()),
            &cuadro,anclajePersonaje,1.0,1.0,color,personaje->obtenerIconoSobreLaCabeza(),personaje->obtenerNumeroDeSerie()});
    }
    for (const auto& objeto : controladorObservado->obtenerObjetos()) {
        if (!objeto->obtenerEsVisible() || !posicionVisible(objeto->obtenerPosicionX(),objeto->obtenerPosicionY())) continue;
        const auto categoria=objeto->obtenerCategoria();
        if (categoria==CategoriaDeObjeto::LamparaOscilante) continue;
        const auto indice=static_cast<std::size_t>(categoria);
        if (indice>=texturasDeObjeto.size()) continue;
        const QPixmap* textura=&texturasDeObjeto[indice];
        const int evidencia=objeto->obtenerCodigoDeEvidencia();
        if (categoria==CategoriaDeObjeto::EvidenciaDeSospechoso && evidencia>=0 && evidencia<static_cast<int>(texturasDeEvidencia.size()))
            textura=&texturasDeEvidencia[evidencia];
        const QPointF anclaje(textura->width()*mitad,categoria==CategoriaDeObjeto::MarcaEnSuelo || categoria==CategoriaDeObjeto::BalaDeCanon
            ?textura->height()*mitad:textura->height()-4.0);
        agregarElemento({objeto->calcularOrdenDeDibujo(),proyeccion.proyectar(objeto->obtenerPosicionX(),objeto->obtenerPosicionY(),objeto->obtenerAlturaZ()),
            textura,anclaje,escalaDeObjeto,1.0,QColor(238,195,57),IconoSobreLaCabeza::Ninguno,objeto->obtenerNumeroDeSerie()});
    }
    for (const auto casilla : controladorObservado->obtenerCasillasCanones()) {
        const double x=casilla.columna+mitad,y=casilla.fila+mitad;
        if (posicionVisible(x,y))
            agregarElemento({x+y,proyeccion.proyectar(x,y),&canon,QPointF(64,119),escalaDeCanon,1.0,colorPared});
    }
    const auto* trampa=controladorObservado->obtenerTrampa();
    if (trampa && trampa->obtenerEstadoActual()==EstadoDeLaTrampa::DisparadaConCaptura && posicionVisible(trampa->obtenerPosicionX(),trampa->obtenerPosicionY())) {
        const auto& variante=controladorObservado->obtenerCaso()->obtenerVarianteDeTrampa().claveDelDibujo;
        const std::size_t indice=variante==QLatin1String("red")?1:variante==QLatin1String("cepo")?2:variante==QLatin1String("cajon")?3:0;
        agregarElemento({trampa->calcularOrdenDeDibujo(),proyeccion.proyectar(trampa->obtenerPosicionX(),trampa->obtenerPosicionY()),
            &trampasActivadas[indice],QPointF(64,120),1.0,1.0,colorGuardia,IconoSobreLaCabeza::Ninguno,trampa->obtenerNumeroDeSerie()});
    }
    std::sort(listaDeElementosVisibles.begin(),listaDeElementosVisibles.end(),[](const auto& a,const auto& b){
        if (a.ordenDeDibujo!=b.ordenDeDibujo) return a.ordenDeDibujo<b.ordenDeDibujo;
        return a.numeroDeSerie<b.numeroDeSerie;
    });
}

void VistaDelJuego::pintarElementosOrdenadosPorProfundidad(QPainter& pintor)
{
    for (const auto& elemento : listaDeElementosVisibles) {
        pintor.setOpacity(elemento.opacidad);
        if (elemento.textura && !elemento.textura->isNull())
            pintarTextura(pintor,*elemento.textura,elemento.posicionEnPantalla,elemento.anclaje,elemento.escala);
        else {
            pintor.setBrush(elemento.colorProvisional);
            pintor.setPen(Qt::NoPen);
            pintor.drawRoundedRect(QRectF(elemento.posicionEnPantalla-QPointF(12,34),QSizeF(24,34)),4,4);
        }
        if (elemento.iconoSuperior!=IconoSobreLaCabeza::Ninguno) {
            const auto indice=static_cast<std::size_t>(elemento.iconoSuperior);
            const QPointF posicion=elemento.posicionEnPantalla-QPointF(0,AnimadorDeSprites::anclajeY+tamanoDeIcono);
            if (indice<iconosDeEstado.size() && !iconosDeEstado[indice].isNull()) {
                const auto& icono=iconosDeEstado[indice];
                pintarTextura(pintor,icono,posicion,QPointF(icono.width()*mitad,icono.height()*mitad),tamanoDeIcono/icono.width());
            } else {
                pintor.setPen(Qt::white);
                pintor.drawText(QRectF(posicion-QPointF(12,12),QSizeF(24,24)),Qt::AlignCenter,
                    elemento.iconoSuperior==IconoSobreLaCabeza::SignoDeInterrogacion?QStringLiteral("?"):QStringLiteral("!"));
            }
        }
    }
    pintor.setOpacity(1.0);
}

void VistaDelJuego::pintarLampara(QPainter& pintor)
{
    for (const auto& objeto : controladorObservado->obtenerObjetos()) {
        if (!objeto->obtenerEsVisible() || objeto->obtenerCategoria()!=CategoriaDeObjeto::LamparaOscilante
            || !posicionVisible(objeto->obtenerAnclajeX(),objeto->obtenerAnclajeY())) continue;
        const auto base=proyeccion.proyectar(objeto->obtenerAnclajeX(),objeto->obtenerAnclajeY());
        pintarTextura(pintor,soportePendulo,base,QPointF(40,119));
        pintor.save();
        pintor.translate(base-QPointF(0,alturaDelPivoteEnPixeles));
        pintor.rotate(-objeto->obtenerAnguloDeLampara()*gradosPorRadian);
        const auto& lampara=texturasDeObjeto[static_cast<std::size_t>(CategoriaDeObjeto::LamparaOscilante)];
        if (!lampara.isNull()) pintarTextura(pintor,lampara,QPointF(),QPointF(64,6),escalaDeLampara);
        else {
            pintor.setPen(QPen(Qt::darkYellow,2));
            pintor.drawLine(QPointF(),QPointF(0,24));
            pintor.setBrush(QColor(250,203,82));
            pintor.drawEllipse(QPointF(0,29),6,8);
        }
        pintor.restore();
        break;
    }
}

void VistaDelJuego::paintEvent(QPaintEvent*)
{
    QPainter pintor(this);
    pintor.fillRect(rect(),QColor(24,35,42));
    if (!controladorObservado || !controladorObservado->obtenerMapa() || !controladorObservado->obtenerScooby()) return;
    pintor.setRenderHint(QPainter::Antialiasing);
    actualizarPosicionDeCamara();
    pintarSueloYCapasDeBloqueo(pintor);
    pintarAdvertenciasDeCanonesYTrampa(pintor);
    recolectarYOrdenarElementosVisibles();
    pintarElementosOrdenadosPorProfundidad(pintor);
    pintarLampara(pintor);
    const auto& scooby=*controladorObservado->obtenerScooby();
    capaDeLuz.dibujar(pintor,size(),proyeccion.proyectar(scooby.obtenerPosicionX(),scooby.obtenerPosicionY()),
        controladorObservado->obtenerReloj().obtenerFactorDeOscuridad(),controladorObservado->obtenerNieblaActiva());
    pintarObjetivoDeGuia(pintor);
    const double oscuridad=efectos.obtenerOscurecimiento();
    if (oscuridad>0.0) pintor.fillRect(rect(),QColor(0,0,0,qRound(oscuridad*opacidadMaxima)));
}

void VistaDelJuego::precargarArquitectura()
{
    const QString raiz=QStringLiteral(":/recursos_estaticos/");
    const QString carpeta=raiz+QStringLiteral("imagenes/arquitectura/");
    QFile archivo(carpeta+QStringLiteral("anclajes.json"));
    if (!archivo.open(QIODevice::ReadOnly)) return;
    const auto anclajes=QJsonDocument::fromJson(archivo.readAll()).object();
    const std::array<QString,cantidadDeTexturasDeArquitectura> claves{
        QStringLiteral("iglesia"),QStringLiteral("garita"),QStringLiteral("compuerta_cerrada"),
        QStringLiteral("compuerta_abierta"),QStringLiteral("fuente"),QStringLiteral("pozo"),
        QStringLiteral("escalinata"),QStringLiteral("arbol"),QStringLiteral("farol")};
    for (std::size_t indice=0;indice<claves.size();++indice) {
        const auto datos=anclajes.value(claves[indice]).toObject();
        auto& textura=texturasDeArquitectura[indice];
        textura.clave=claves[indice];
        const QString nombre=datos.value(QStringLiteral("archivo")).toString();
        if (nombre!=claves[indice]+QStringLiteral(".png")) continue;
        textura.imagen.load(carpeta+nombre);
        const auto anclaje=datos.value(QStringLiteral("anclaje_inferior_provisional")).toObject();
        textura.anclaje=QPointF(anclaje.value(QStringLiteral("x")).toDouble(),anclaje.value(QStringLiteral("y")).toDouble());
    }
    QFile configuracion(raiz+QStringLiteral("mapas/configuracion_visual.json"));
    if (configuracion.open(QIODevice::ReadOnly))
        configuracionVisual=QJsonDocument::fromJson(configuracion.readAll()).object();
}

void VistaDelJuego::prepararDecoracionesDelNivel(const Mapa& mapa)
{
    const auto entradas=configuracionVisual.value(nivelActual==1?QStringLiteral("decoracion_nivel1"):
        QStringLiteral("decoracion_nivel2")).toArray();
    for (const auto& valor : entradas) {
        const auto entrada=valor.toArray();
        if (entrada.size()!=4 || decoracionesDelNivel.size()>=capacidadDeDecoraciones) continue;
        const QString clave=entrada.at(0).toString();
        const CoordenadaCasilla casilla{entrada.at(1).toInt(-1),entrada.at(2).toInt(-1)};
        const double escala=entrada.at(3).toDouble();
        if (!mapa.esCasillaValida(casilla.columna,casilla.fila) || !std::isfinite(escala) || escala<=0.0) continue;
        const auto textura=std::find_if(texturasDeArquitectura.cbegin(),texturasDeArquitectura.cend(),
            [&clave](const auto& candidata){return candidata.clave==clave;});
        if (textura!=texturasDeArquitectura.cend() && !textura->imagen.isNull())
            decoracionesDelNivel.push_back({casilla,&*textura,escala});
    }
}

void VistaDelJuego::establecerObjetivoDeGuia(const ObjetivoDeGuia& objetivo)
{
    objetivoDeGuia=objetivo;
    update();
}

void VistaDelJuego::pintarObjetivoDeGuia(QPainter& pintor)
{
    if (objetivoDeGuia.tipo==TipoObjetivoDeGuia::Ninguno || !controladorObservado) return;
    QPointF destino;
    QString rotulo=objetivoDeGuia.rotulo;
    bool encontrado=false;
    double altura=alturaDeRotuloSuelo;
    bool listo=false;
    if (objetivoDeGuia.tipo==TipoObjetivoDeGuia::Personaje) {
        for (const auto& personaje : controladorObservado->obtenerPersonajes()) {
            if (!personaje->obtenerEsVisible() || personaje->obtenerClaveDeDialogo()!=objetivoDeGuia.clave) continue;
            destino=proyeccion.proyectar(personaje->obtenerPosicionX(),personaje->obtenerPosicionY());
            altura=alturaDeRotuloPersonaje;
            encontrado=true;
            break;
        }
    } else if (objetivoDeGuia.tipo==TipoObjetivoDeGuia::Lampara) {
        for (const auto& objeto : controladorObservado->obtenerObjetos()) {
            if (!objeto->obtenerEstaActivo() || objeto->obtenerCategoria()!=CategoriaDeObjeto::LamparaOscilante) continue;
            destino=proyeccion.proyectar(objeto->obtenerAnclajeX(),objeto->obtenerAnclajeY());
            altura=alturaDeRotuloLampara;
            const auto* scooby=controladorObservado->obtenerScooby();
            const double dx=scooby->obtenerPosicionX()-objeto->obtenerAnclajeX();
            const double dy=scooby->obtenerPosicionY()-objeto->obtenerAnclajeY();
            const double radio=MisionBase::radioDeInteraccionEnCasillas;
            if (dx*dx+dy*dy<=radio*radio) {
                listo=objeto->estaLamparaEnAnguloMaximo();
                rotulo=listo?QStringLiteral("E · ¡AHORA!"):QStringLiteral("Espera el extremo");
            }
            encontrado=true;
            break;
        }
    } else if (controladorObservado->obtenerMapa()->esCasillaValida(objetivoDeGuia.casilla.columna,objetivoDeGuia.casilla.fila)) {
        destino=proyeccion.proyectar(objetivoDeGuia.casilla.columna+mitad,objetivoDeGuia.casilla.fila+mitad);
        encontrado=true;
    }
    if (!encontrado || width()<anchoDeRotuloDeGuia+2*margenDeGuia || height()<altoDeRotuloDeGuia+2*margenDeGuia) return;
    const QPointF posicion=destino-QPointF(0,altura);
    const double x=std::clamp(posicion.x()-anchoDeRotuloDeGuia*mitad,margenDeGuia,width()-anchoDeRotuloDeGuia-margenDeGuia);
    const double y=std::clamp(posicion.y()-altoDeRotuloDeGuia,margenDeGuia,height()-altoDeRotuloDeGuia-margenDeGuia);
    const QRectF caja(x,y,anchoDeRotuloDeGuia,altoDeRotuloDeGuia);
    const QColor acento=listo?QColor(125,225,128):QColor(244,201,103);
    pintor.save();
    pintor.setOpacity(1.0);
    pintor.setPen(QPen(acento,1.5));
    pintor.setBrush(QColor(27,39,45,240));
    pintor.drawRoundedRect(caja,5,5);
    pintor.setPen(acento);
    pintor.drawText(caja,Qt::AlignCenter,rotulo);
    const QPointF centro=caja.center();
    const QPointF diferencia=destino-centro;
    const double longitud=std::hypot(diferencia.x(),diferencia.y());
    if (longitud>longitudDePunta) {
        const QPointF direccion=diferencia/longitud;
        const QPointF perpendicular(-direccion.y(),direccion.x());
        const double distanciaX=std::abs(direccion.x())>0.0001?anchoDeRotuloDeGuia*mitad/std::abs(direccion.x()):1e6;
        const double distanciaY=std::abs(direccion.y())>0.0001?altoDeRotuloDeGuia*mitad/std::abs(direccion.y()):1e6;
        const QPointF base=centro+direccion*std::min(distanciaX,distanciaY);
        const QPointF vertices[3]={base+direccion*longitudDePunta,base+perpendicular*longitudDePunta*mitad,base-perpendicular*longitudDePunta*mitad};
        pintor.setPen(Qt::NoPen);
        pintor.setBrush(acento);
        pintor.drawPolygon(vertices,3);
    }
    pintor.restore();
}
