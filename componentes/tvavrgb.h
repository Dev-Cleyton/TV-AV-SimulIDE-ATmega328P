#ifndef TVAVRGB_H
#define TVAVRGB_H

#include "component.h"
#include "e-element.h"
#include <QImage>
#include <QTimer>
#include <stdint.h>

class LibraryItem;
class QGraphicsSceneMouseEvent;
class TvAvExpandWindow;

class TvAvRgb : public Component, public eElement
{
public:
    TvAvRgb( QString type, QString id );
    virtual ~TvAvRgb();
    static Component* construct( QString type, QString id );
    static LibraryItem* libraryItem();
    virtual void initialize() override;
    virtual void stamp() override;
    virtual void voltChanged() override;
    virtual void paint( QPainter* p,
                        const QStyleOptionGraphicsItem* option,
                        QWidget* widget ) override;
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
private:
    void fillVideoUntil( uint64_t t );
    void startNewLine( uint64_t t );
    QImage m_frame;   // quadro em construcao
    QImage m_display; // ultimo quadro completo exibido
    QTimer m_refreshTimer; // GUI: independentemente da frequencia dos pulsos
    TvAvExpandWindow* m_expandWindow; // janela grande opcional
    bool m_syncHigh;
    bool m_videoHigh;
    bool m_started;
    bool m_active;
    int m_line;
    uint64_t m_lastFall;
    uint64_t m_activeStart;
    uint64_t m_segmentStart;
    uint64_t m_colorPulseStart; // inicio do pulso RGB no SYNC baixo
    bool m_colorPulseActive;
    QRgb m_lineInk; // RGB111 recebido pelo VIDEO em blanking
};

#endif
