#include "tvav8.h"
#include "itemlibrary.h"
#include "pin.h"
#include "simulator.h"
#include "tvavexpand.h"
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QColor>
#include <QPen>
#include <QtGlobal>

namespace {
    const int TV_W = 128;
    const int TV_H = 96;
    const uint64_t PS_PER_US = 1000000ULL;
    const uint64_t ACTIVE_PS = 100ULL * PS_PER_US;
    const uint64_t FRAME_GAP_PS = 1000ULL * PS_PER_US;
}

Component* TvAv8::construct( QString type, QString id )
{ return new TvAv8( type, id ); }

LibraryItem* TvAv8::libraryItem()
{
    return new LibraryItem( "TV_AV_V8", "Displays", "displays.png",
                            "TV_AV_V8", TvAv8::construct );
}

TvAv8::TvAv8( QString type, QString id )
    : Component( type, id )
    , eElement( id )
    , m_frame( TV_W, TV_H, QImage::Format_RGB32 )
    , m_display( TV_W, TV_H, QImage::Format_RGB32 )
    , m_expandWindow( nullptr )
    , m_syncHigh( false )
    , m_videoHigh( false )
    , m_started( false )
    , m_active( false )
    , m_line( -1 )
    , m_lastFall( 0 )
    , m_activeStart( 0 )
    , m_segmentStart( 0 )
{
    m_graphical = true;
    m_area = QRect( -136, -94, 272, 188 );
    m_pin.resize( 3 );
    m_pin[0] = new Pin( 180, QPoint(-140,-48), id+"-SYNC", 0, this );
    m_pin[1] = new Pin( 180, QPoint(-140,  0), id+"-VIDEO", 1, this );
    m_pin[2] = new Pin( 180, QPoint(-140, 48), id+"-GND", 2, this );
    m_frame.fill( qRgb(0,0,0) );
    m_display.fill( qRgb(0,0,0) );
    // Nenhuma chamada update() sera feita nos callbacks eletricos.
    m_refreshTimer.setInterval( 75 ); // limite de atualizacao da GUI; reduz carga com 3 TVs
    QObject::connect( &m_refreshTimer, &QTimer::timeout, &m_refreshTimer, [this]() {
        Simulator* sim = Simulator::self();
        if( sim && sim->isRunning() )
        {
            update();
            // Atualiza a janela ampliada no timer GUI, nunca em voltChanged().
            if( m_expandWindow && m_expandWindow->isVisible() )
                m_expandWindow->setFrame( m_display );
        }
    } );
    m_refreshTimer.start();
}

TvAv8::~TvAv8()
{
    m_refreshTimer.stop();
    delete m_expandWindow;
    m_expandWindow = nullptr;
}

void TvAv8::initialize()
{
    m_syncHigh = false;
    m_videoHigh = false;
    m_started = false;
    m_active = false;
    m_line = -1;
    m_lastFall = 0;
    m_activeStart = 0;
    m_segmentStart = 0;
    m_frame.fill( qRgb(0,0,0) );
    m_display.fill( qRgb(0,0,0) );
    update(); // somente na inicializacao
}

void TvAv8::stamp()
{
    for( int i=0; i<3; ++i ) m_pin[i]->changeCallBack( this );
    voltChanged();
}

void TvAv8::fillVideoUntil( uint64_t t )
{
    if( !m_active || m_line < 0 || m_line >= TV_H ) return;
    if( t <= m_segmentStart ) return;
    uint64_t begin = m_segmentStart > m_activeStart ? m_segmentStart-m_activeStart : 0;
    uint64_t end   = t > m_activeStart ? t-m_activeStart : 0;
    if( begin > ACTIVE_PS ) begin = ACTIVE_PS;
    if( end > ACTIVE_PS ) end = ACTIVE_PS;
    int x0 = int(begin * TV_W / ACTIVE_PS);
    int x1 = int(end   * TV_W / ACTIVE_PS);
    if( x1 > TV_W ) x1 = TV_W;
    const QRgb color = m_videoHigh ? qRgb(255,255,255) : qRgb(0,0,0);
    QRgb* scan = reinterpret_cast<QRgb*>( m_frame.scanLine( m_line ) );
    for( int x=x0; x<x1; ++x ) scan[x] = color;
    m_segmentStart = t;
}

void TvAv8::startNewLine( uint64_t t )
{
    if( m_active ) fillVideoUntil( t );
    m_active = false;
    if( !m_started || t < m_lastFall || t-m_lastFall > FRAME_GAP_PS )
    {
        // O intervalo de quadro indica que o anterior terminou.
        // Publicar SOMENTE um quadro completo: evita mostrar varredura parcial.
        if( m_started && m_line == TV_H-1 )
        {
            m_display.swap( m_frame ); // troca implicita, sem copiar 12.288 pixels
        }
        m_line = 0;
        m_frame.fill( qRgb(0,0,0) );
        m_started = true;
    }
    else
    {
        m_line = (m_line+1) % TV_H;
        QRgb* scan = reinterpret_cast<QRgb*>( m_frame.scanLine( m_line ) );
        for( int x=0; x<TV_W; ++x ) scan[x] = qRgb(0,0,0);
    }
    m_lastFall = t;
}

void TvAv8::voltChanged()
{
    const double ref = m_pin[2]->getVoltage();
    const bool syncHigh = m_pin[0]->getVoltage() - ref >= 2.5;
    const bool videoHigh = m_pin[1]->getVoltage() - ref >= 2.5;
    const uint64_t now = Simulator::self()->circTime();

    if( syncHigh != m_syncHigh )
    {
        if( !syncHigh ) startNewLine( now );
        else if( m_started )
        {
            m_active = true;
            m_activeStart = now;
            m_segmentStart = now;
        }
    }
    if( videoHigh != m_videoHigh )
    {
        fillVideoUntil( now );
        m_videoHigh = videoHigh;
    }
    m_syncHigh = syncHigh;
    // Sem update() aqui: eventos eletricos podem ocorrer milhares de vezes/s.
}

void TvAv8::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    if( event->button() == Qt::LeftButton &&
        TvAvExpand::buttonRect().contains( event->pos() ) )
    {
        if( !m_expandWindow )
            m_expandWindow = new TvAvExpandWindow("TV_AV V8");

        if( m_expandWindow->isVisible() ) m_expandWindow->hide();
        else
        {
            m_expandWindow->setFrame( m_display );
            m_expandWindow->show();
            m_expandWindow->raise();
            m_expandWindow->activateWindow();
        }
        event->accept();
        return;
    }
    Component::mousePressEvent(event);
}

void TvAv8::paint( QPainter* p,
                  const QStyleOptionGraphicsItem* option,
                  QWidget* widget )
{
    Component::paint( p, option, widget );
    p->save();
    p->setPen( QPen(QColor(75,75,75),2) );
    p->setBrush( QColor(40,40,40) );
    p->drawRoundedRect( QRectF(-134,-92,268,184),7,7 );
    p->setPen( QColor(130,130,130) );
    p->setBrush( Qt::black );
    p->drawRect( QRectF(-123,-81,246,148) );
    // 128x96: pixels quadrados, escala exata 1.5 x 1.5.
    p->setRenderHint( QPainter::SmoothPixmapTransform, false );
    p->drawImage( QRectF(-96,-79,192,144), m_display );
    p->setPen( Qt::white );
    p->drawText( QRectF(-113,70,194,14), Qt::AlignCenter, "TV_AV / V8 - 128x96" );
    TvAvExpand::drawButton( p );
    p->setPen( QColor(220,220,220) );
    p->drawText( QRectF(-131,-58,30,14), Qt::AlignLeft, "S" );
    p->drawText( QRectF(-131,-10,30,14), Qt::AlignLeft, "V" );
    p->drawText( QRectF(-131,38,30,14), Qt::AlignLeft, "G" );
    p->setPen( Qt::NoPen );
    p->setBrush( m_syncHigh ? QColor(45,220,75) : QColor(190,55,55) );
    p->drawEllipse( QRectF(101,-88,8,8) );
    p->setBrush( m_videoHigh ? QColor(45,220,75) : QColor(190,55,55) );
    p->drawEllipse( QRectF(112,-88,8,8) );
    p->restore();
    Component::paintSelected( p );
}
