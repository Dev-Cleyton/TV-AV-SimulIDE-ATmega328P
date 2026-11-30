#ifndef TVAVEXPAND_H
#define TVAVEXPAND_H

// Janela independente de ampliacao do display; nao altera os pinos ou a
// geometria do componente no circuito do SimulIDE.
// Qt 5.12 / C++11 - sem Q_OBJECT e sem compilacao MOC adicional.

#include <QWidget>
#include <QImage>
#include <QPainter>
#include <QFont>
#include <QRectF>
#include <QKeyEvent>
#include <QtGlobal>

namespace TvAvExpand
{
    inline QRectF buttonRect()
    {
        // Botao pequeno, com simbolo de ampliar no canto inferior direito.
        // Mantem a geometria dos 3 componentes e dos pinos intacta.
        return QRectF(103, 72, 27, 14);
    }

    inline void drawButton(QPainter* painter)
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(QPen(QColor(105, 121, 136), 0.8));
        painter->setBrush(QColor(36, 43, 50));
        painter->drawRoundedRect(buttonRect(), 2, 2);

        // Icone vetorial discreto (setas em sentidos opostos).
        // Nao usa fonte ou glifos de sistema operacional.
        painter->setPen(QPen(QColor(175, 190, 202), 1.15));
        painter->drawLine(QPointF(115, 78), QPointF(111, 82));
        painter->drawLine(QPointF(111, 79.5), QPointF(111, 82));
        painter->drawLine(QPointF(111, 82), QPointF(113.5, 82));
        painter->drawLine(QPointF(118, 80), QPointF(122, 76));
        painter->drawLine(QPointF(119.5, 76), QPointF(122, 76));
        painter->drawLine(QPointF(122, 76), QPointF(122, 78.5));
        painter->restore();
    }
}

// Uma janela por TV: resize/maximizar sem tocar nos conectores do circuito.
class TvAvExpandWindow : public QWidget
{
public:
    explicit TvAvExpandWindow(const QString& title)
        : QWidget(nullptr, Qt::Window | Qt::WindowStaysOnTopHint)
    {
        setWindowTitle(title + " - Expand");
        setMinimumSize(256, 192);
        // Fechar no X ou Esc oculta a janela; o componente continua dono dela.
        setAttribute(Qt::WA_DeleteOnClose, false);
        resize(768, 576); // ampliacao inicial 6x da resolucao 128x96
    }

    void setFrame(const QImage& frame)
    {
        if (frame.isNull()) return;

        // Nao manter referencia ao buffer usado pelo simulador: isso evita
        // detach/copy-on-write repetido a cada quadro eletrico e isola o paint.
        // O cacheKey evita repinturas quando nao chegou quadro novo.
        const qint64 key = frame.cacheKey();
        if (key == m_lastSourceKey) return;

        m_frame = frame.copy(); // copia unica do frame novo, independente
        m_lastSourceKey = key;
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.fillRect(rect(), Qt::black);
        if (m_frame.isNull()) return;

        // Manter proporcao 4:3 e pixels nitidos, inclusive ao maximizar.
        const qreal factor = qMin(qreal(width()) / m_frame.width(),
                                   qreal(height()) / m_frame.height());
        const qreal w = m_frame.width() * factor;
        const qreal h = m_frame.height() * factor;
        const QRectF target((width()-w)/2.0, (height()-h)/2.0, w, h);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter.drawImage(target, m_frame);
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Escape)
        {
            hide();
            event->accept();
            return;
        }
        QWidget::keyPressEvent(event);
    }

private:
    QImage m_frame;
    qint64 m_lastSourceKey = 0;
};

#endif // TVAVEXPAND_H
