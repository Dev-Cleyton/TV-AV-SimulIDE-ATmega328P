/***************************************************************************
 *   Copyright (C) 2010 by Santiago González                               *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QSplitter>
#include <QToolButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QDesktopServices>
#include <QSettings>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QDialog>
#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QGraphicsPathItem>
#include <QPainterPath>
#include <QGraphicsView>
#include <QWheelEvent>
#include <QLineF>
#include <QTimer>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QDir>
#include <QDirIterator>
#include <QDomDocument>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QMultiMap>
#include <QtGlobal>
#include <QKeySequence>
#include <QMap>
#include <QVector>
#include <algorithm>

#include "circuitwidget.h"
#include "editorwindow.h"
#include "mainwindow.h"
#include "simulator.h"
#include "circuit.h"
#include "connectorline.h"
#include "appdialog.h"
#include "filebrowser.h"
#include "infowidget.h"
#include "about.h"
#include "utils.h"

// SimulIDE UX V3 - controle de grade + mapa de ligacoes.
// O mapa apresenta conectividade real; nao presume encapsulamentos fisicos.
namespace {
// Viewer-specific zoom; no Q_OBJECT and no changes to the electrical simulation.
class UxPhysicalZoomView : public QGraphicsView
{
public:
    explicit UxPhysicalZoomView(QGraphicsScene* canvas, QWidget* parent=nullptr)
        : QGraphicsView(canvas,parent)
    {
        setTransformationAnchor(QGraphicsView::AnchorViewCenter);
        setResizeAnchor(QGraphicsView::AnchorViewCenter);
    }

    void setZoomIndicator(QLabel* indicator)
    {
        m_zoomIndicator=indicator;
        syncZoomIndicator();
    }

    void zoomBy(qreal multiplier)
    {
        const qreal current=transform().m11();
        if(current<=0 || multiplier<=0) return;
        const qreal lower=0.03, upper=6.0;
        if(multiplier>1 && current>=upper) return;
        if(multiplier<1 && current<=lower) return;
        const qreal desired=qBound(lower,current*multiplier,upper);
        scale(desired/current,desired/current);
        syncZoomIndicator();
    }

    void zoomOriginal()
    {
        resetTransform();
        syncZoomIndicator();
    }

    void zoomFit()
    {
        if(!scene() || scene()->sceneRect().isEmpty()) return;
        fitInView(scene()->sceneRect().adjusted(-28,-28,28,28),Qt::KeepAspectRatio);
        syncZoomIndicator();
    }

protected:
    void wheelEvent(QWheelEvent* event) override
    {
        if((event->modifiers() & Qt::ControlModifier) && event->angleDelta().y()!=0)
        {
            setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
            zoomBy(event->angleDelta().y()>0 ? 1.2 : 1.0/1.2);
            setTransformationAnchor(QGraphicsView::AnchorViewCenter);
            event->accept();
            return;
        }
        QGraphicsView::wheelEvent(event);
    }

private:
    void syncZoomIndicator()
    {
        if(m_zoomIndicator)
            m_zoomIndicator->setText(QString::number(qRound(transform().m11()*100))+QLatin1Char('%'));
    }
    QLabel* m_zoomIndicator=nullptr;
};
QIcon uxGridIcon()
{
    QPixmap canvas( 20, 20 );
    canvas.fill( Qt::transparent );
    QPainter painter( &canvas );
    painter.setRenderHint( QPainter::Antialiasing, true );
    painter.setPen( QPen( QColor(70, 84, 103), 1.5 ) );
    for( int y=4; y<=16; y+=6 )
        for( int x=4; x<=16; x+=6 ) painter.drawEllipse( QPointF(x,y), 1.25, 1.25 );
    return QIcon( canvas );
}

QIcon uxWiringIcon()
{
    QPixmap canvas( 20, 20 );
    canvas.fill( Qt::transparent );
    QPainter painter( &canvas );
    painter.setRenderHint( QPainter::Antialiasing, true );
    painter.setPen( QPen( QColor(59, 85, 112), 1.5 ) );
    painter.drawRect( QRectF(1.8, 4.5, 5.5, 6.5) );
    painter.drawRect( QRectF(12.7, 9.5, 5.5, 6.5) );
    painter.drawLine( QPointF(7.3,7.5), QPointF(10,7.5) );
    painter.drawLine( QPointF(10,7.5), QPointF(10,12.5) );
    painter.drawLine( QPointF(10,12.5), QPointF(12.7,12.5) );
    painter.setBrush( QColor(42, 156, 107) );
    painter.drawEllipse( QPointF(10, 7.5), 1.5, 1.5 );
    return QIcon( canvas );
}

struct UxWireRecord {
    QString uid;
    QString origin;
    QString destination;
    QString fromBlock;
    QString toBlock;
    QString fromPin;
    QString toPin;
    // Referencias apenas em memoria; usadas na renderizacao imediata.
    // A tabela V3 continua exibindo os identificadores originais.
    Pin* fromReference = nullptr;
    Pin* toReference = nullptr;
};

// Um SubCircuit do SimulIDE representa pinos externos por componentes
// Tunnel filhos. No mapa visual precisamos agrupa-los no componente pai,
// nunca tratar cada Tunnel como um circuito integrado independente.
Component* uxVisualOwner(Pin* pin)
{
    if(!pin) return nullptr;
    Component* owner=pin->component();
    if(!owner) return nullptr;
    if(owner->itemType() == QStringLiteral("Tunnel"))
    {
        Component* parent=dynamic_cast<Component*>(owner->parentItem());
        if(parent && pin->pinId().startsWith(parent->getUid()+QLatin1Char('-')))
            return parent;
    }
    return owner;
}

QString uxOwnerName( Pin* pin )
{
    if( !pin ) return QStringLiteral("(terminal desconhecido)");
    Component* owner = pin->component();
    return owner ? owner->getUid() : QStringLiteral("(sem componente)");
}

QString uxShortPin( Pin* pin, const QString& owner )
{
    if( !pin ) return QStringLiteral("?");
    QString full = pin->pinId();
    if( full.startsWith(owner + QStringLiteral("-")) )
        full.remove(0, owner.length()+1);
    return full.isEmpty() ? QStringLiteral("?") : full;
}

QVector<UxWireRecord> uxConnections( Circuit* circuit )
{
    QVector<UxWireRecord> records;
    if( !circuit ) return records;
    for( Connector* wire : *circuit->conList() )
    {
        if( !wire || wire == circuit->getNewConnector() ) continue;
        Pin* a = wire->startPin();
        Pin* b = wire->endPin();
        if( !a || !b ) continue;  // nao mostrar conexoes ainda abertas
        UxWireRecord r;
        r.uid = wire->getUid();
        r.fromBlock = uxOwnerName(a);
        r.toBlock = uxOwnerName(b);
        r.fromPin = uxShortPin(a, r.fromBlock);
        r.toPin = uxShortPin(b, r.toBlock);
        r.fromReference=a;
        r.toReference=b;
        r.origin = r.fromBlock + QStringLiteral(" / ") + r.fromPin;
        r.destination = r.toBlock + QStringLiteral(" / ") + r.toPin;
        records.append( r );
    }
    return records;
}

// V4.3.1: interpretação conservadora dos .package instalados.
// Corrige agrupamento de pinos Tunnel pertencentes a um SubCircuit.
// NOTA: estas coordenadas são do desenho do SimulIDE, NÃO de um footprint físico.
struct UxPackagePin {
    QString id;
    QString label;
    QPointF point;
    int angle = 0;
    qreal length = 8;
};
struct UxPackageGraphic {
    QString path;
    qreal width = 0;
    qreal height = 0;
    qreal minX = 0;
    qreal minY = 0;
    qreal maxX = 0;
    qreal maxY = 0;
    QMap<QString, UxPackagePin> pins;
    bool valid = false;
};
struct UxVisualBlock {
    QString uid;
    QPointF origin;
    QRectF body;
    QRectF cell;
    UxPackageGraphic graphic;
    QMap<QString, QPointF> terminalPoints;
    QStringList visualPins; // IDs reais, sem atribuir numero de pino fisico
    qreal scale = 1;
    bool matched = false;
};

bool uxParsePackage(const QString& path, UxPackageGraphic* out)
{
    if(!out) return false;
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly) || file.size() > 1024*1024) return false;
    QDomDocument xml;
    if(!xml.setContent(&file)) return false;
    QDomElement root = xml.documentElement();
    if(root.tagName() != QStringLiteral("packageB")) return false;
    bool wOk=false, hOk=false;
    const int w = root.attribute(QStringLiteral("width")).toInt(&wOk);
    const int h = root.attribute(QStringLiteral("height")).toInt(&hOk);
    if(!wOk || !hOk || w<=0 || h<=0 || w>4096 || h>4096) return false;
    UxPackageGraphic result;
    result.width = w*8.0;
    result.height = h*8.0;
    result.minX=0; result.minY=0;
    result.maxX=result.width; result.maxY=result.height;
    QDomNodeList nodes = root.elementsByTagName(QStringLiteral("pin"));
    if(nodes.count()==0 || nodes.count()>512) return false;
    for(int i=0; i<nodes.size(); ++i)
    {
        const QDomElement pin = nodes.at(i).toElement();
        const QString id = pin.attribute(QStringLiteral("id")).trimmed();
        if(id.isEmpty() || result.pins.contains(id)) return false; // IDs ambíguos
        bool xOk=false, yOk=false, aOk=false, lOk=false;
        const qreal x = pin.attribute(QStringLiteral("xpos")).toDouble(&xOk);
        const qreal y = pin.attribute(QStringLiteral("ypos")).toDouble(&yOk);
        const int angle = pin.attribute(QStringLiteral("angle")).toInt(&aOk);
        const qreal length = pin.attribute(QStringLiteral("length")).toDouble(&lOk);
        if(!xOk || !yOk || !aOk || !lOk || !qIsFinite(x) || !qIsFinite(y)
           || !qIsFinite(length) || qAbs(x)>100000 || qAbs(y)>100000
           || length<0 || length>2048) return false;
        UxPackagePin p;
        p.id=id; p.label=pin.attribute(QStringLiteral("label"));
        p.point=QPointF(x,y); p.angle=angle; p.length=length;
        result.pins.insert(id,p);
        result.minX=qMin(result.minX,x-8);
        result.minY=qMin(result.minY,y-8);
        result.maxX=qMax(result.maxX,x+8);
        result.maxY=qMax(result.maxY,y+8);
    }
    result.path=path;
    result.valid=true;
    *out=result;
    return true;
}

// Índice apenas do catálogo local. Nada é baixado ou alterado.
QMultiMap<QString, QString> uxPackageIndex()
{
    QMultiMap<QString, QString> index;
    MainWindow* main=MainWindow::self();
    if(!main) return index;
    QStringList roots;
    roots << main->getFilePath(QStringLiteral("data"));
    // A estrutura de build do Qt pode copiar a arvore data ao lado do exe.
    roots << QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(QStringLiteral("data"));
    if(!main->userPath().isEmpty()) roots << main->userPath();
    if(Circuit::self() && !Circuit::self()->getFilePath().isEmpty())
    {
        QDir dir=QFileInfo(Circuit::self()->getFilePath()).absoluteDir();
        roots << dir.absoluteFilePath(QStringLiteral("data"));
    }
    QSet<QString> seen;
    for(const QString& root : roots)
    {
        QDir directory(root);
        if(!directory.exists()) continue;
        QDirIterator it(directory.absolutePath(),QStringList()<<QStringLiteral("*.package"),
                        QDir::Files,QDirIterator::Subdirectories);
        int checked=0;
        while(it.hasNext() && checked<4000)
        {
            const QString path=it.next();
            const QString canonical=QFileInfo(path).canonicalFilePath();
            if(!canonical.isEmpty() && !seen.contains(canonical))
            {
                seen.insert(canonical);
                index.insert(QFileInfo(path).completeBaseName().toCaseFolded(),path);
            }
            ++checked;
        }
    }
    return index;
}

// Aceita SOMENTE um arquivo de nome exato e todos os terminais conectados
// devem ter um ID distinto, registrado dentro do .package.
UxPackageGraphic uxResolvePackage(Component* component, const QStringList& pins,
                                  const QMultiMap<QString, QString>& catalog)
{
    UxPackageGraphic none;
    if(!component || pins.isEmpty()) return none;
    // Prioridade ao caminho EXPLÍCITO do componente Package, quando disponível.
    if(component->itemType() == QStringLiteral("Package"))
    {
        const QString named = component->getPropStr(QStringLiteral("Package_File"));
        if(!named.isEmpty())
        {
            QString path = named;
            QFileInfo info(path);
            if(!info.isAbsolute() && Circuit::self())
            {
                const QString circ = Circuit::self()->getFilePath();
                if(!circ.isEmpty())
                    path=QFileInfo(circ).absoluteDir().absoluteFilePath(path);
            }
            UxPackageGraphic declared;
            if(uxParsePackage(path,&declared))
            {
                bool all=true;
                for(const QString& pin : pins)
                    if(!declared.pins.contains(pin)) { all=false; break; }
                if(all) return declared;
            }
            return none;  // caminho explícito inválido: nunca substituir por suposição
        }
    }
    QString prefix=component->getUid();
    const int last=prefix.lastIndexOf(QLatin1Char('-'));
    if(last>0) prefix=prefix.left(last);
    const QList<QString> paths=catalog.values(prefix.toCaseFolded());
    // Nunca escolher arbitrariamente entre múltiplos nomes/variantes.
    if(paths.size()!=1) return none;
    UxPackageGraphic result;
    if(!uxParsePackage(paths.first(),&result)) return none;
    for(const QString& pin : pins)
        if(!result.pins.contains(pin)) return none;
    return result;
}

void uxDrawPackage(QGraphicsScene* canvas, const UxVisualBlock& block)
{
    if(!canvas || !block.matched) return;
    const QRectF area=block.body;
    const QPen bodyPen(QColor(52,77,109),1.2);
    QGraphicsRectItem* outline=canvas->addRect(area,bodyPen,QBrush(QColor(230,240,250)));
    outline->setZValue(2);
    outline->setToolTip(QStringLiteral("Geometria nativa do .package: %1\n"
                                       "Não é pinagem física validada.").arg(block.graphic.path));
    QGraphicsSimpleTextItem* name=canvas->addSimpleText(block.uid);
    QFont titleFont=name->font(); titleFont.setPixelSize(11); titleFont.setBold(true);
    name->setFont(titleFont);
    name->setBrush(QColor(35,52,75));
    name->setPos(area.center().x()-name->boundingRect().width()/2,area.top()+3);
    name->setZValue(4);
    // Usar exatamente a escala empregada no posicionamento dos terminais.
    // Isto evita que os fios apontem para coordenadas diferentes das bolinhas.
    const qreal factor=block.scale;
    const QPointF shift=block.origin;
    QPen pinPen(QColor(57,92,130),1.3);
    for(auto it=block.graphic.pins.constBegin();it!=block.graphic.pins.constEnd();++it)
    {
        const UxPackagePin& pin=it.value();
        const QPointF at=shift + QPointF((pin.point.x()-block.graphic.minX)*factor,
                                         (pin.point.y()-block.graphic.minY)*factor);
        QPointF inside=at;
        if(pin.angle==180) inside.rx()+=pin.length*factor;
        else if(pin.angle==0) inside.rx()-=pin.length*factor;
        else if(pin.angle==90) inside.ry()-=pin.length*factor;
        else if(pin.angle==270) inside.ry()+=pin.length*factor;
        QGraphicsLineItem* stroke=canvas->addLine(QLineF(at,inside),pinPen);
        stroke->setZValue(3);
        stroke->setToolTip(pin.id+QStringLiteral(" / ")+pin.label);
        QGraphicsEllipseItem* dot=canvas->addEllipse(at.x()-2,at.y()-2,4,4,
                                               QPen(QColor(32,122,100)),QBrush(QColor(37,172,130)));
        dot->setZValue(4);
        dot->setToolTip(QStringLiteral("Terminal lógico %1 (%2); NÃO é pino físico verificado")
                       .arg(pin.id,pin.label));
        if(block.graphic.pins.size()<=28)
        {
            QGraphicsSimpleTextItem* lbl=canvas->addSimpleText(pin.label.isEmpty()?pin.id:pin.label.trimmed());
            QFont f=lbl->font(); f.setPixelSize(10); lbl->setFont(f);
            lbl->setBrush(QColor(56,73,98));
            const qreal x=(pin.angle==180) ? inside.x()+2 : (pin.angle==0 ? inside.x()-lbl->boundingRect().width()-2 : inside.x());
            lbl->setPos(x,inside.y()-6);
            lbl->setZValue(4);
        }
    }
}

// Simbolos de familias desenhados por codigo, sem bibliotecas externas.
// Nao sao footprints, nao possuem medidas ou posicoes fisicas certificadas.
QString uxFamily(const QString& uid)
{
    const QString s=uid.toCaseFolded();
    if(s.startsWith(QStringLiteral("node-"))) return QStringLiteral("node");
    if(s.startsWith(QStringLiteral("ground-"))) return QStringLiteral("ground");
    if(s.startsWith(QStringLiteral("led-"))) return QStringLiteral("led");
    if(s.startsWith(QStringLiteral("resistor"))) return QStringLiteral("resistor");
    if(s.startsWith(QStringLiteral("switch-"))) return QStringLiteral("switch");
    if(s.startsWith(QStringLiteral("fixed voltage-")) || s.startsWith(QStringLiteral("battery-")))
        return QStringLiteral("source");
    return QStringLiteral("generic");
}

void uxDrawFamilySymbol(QGraphicsScene* canvas, const QRectF& area, const QString& family, bool compact=false)
{
    if(!canvas || family==QStringLiteral("generic")) return;
    const QPointF center=compact ? area.center()+QPointF(0,9)
                                 : QPointF(area.right()-39,area.center().y());
    const QPen pen(QColor(49,83,112),2.0);
    if(family==QStringLiteral("resistor"))
    {
        QGraphicsRectItem* r=canvas->addRect(center.x()-22,center.y()-8,44,16,pen,
                                             QBrush(QColor(248,248,248)));
        r->setZValue(4);
        canvas->addLine(center.x()-34,center.y(),center.x()-22,center.y(),pen)->setZValue(4);
        canvas->addLine(center.x()+22,center.y(),center.x()+34,center.y(),pen)->setZValue(4);
    }
    else if(family==QStringLiteral("led"))
    {
        QGraphicsEllipseItem* e=canvas->addEllipse(center.x()-13,center.y()-13,26,26,pen,
                                                    QBrush(QColor(225,244,235)));
        e->setZValue(4);
        canvas->addLine(center.x()-19,center.y(),center.x()+19,center.y(),pen)->setZValue(4);
        canvas->addLine(center.x()+16,center.y()-12,center.x()+27,center.y()-23,pen)->setZValue(4);
        canvas->addLine(center.x()+21,center.y()-4,center.x()+33,center.y()-16,pen)->setZValue(4);
    }
    else if(family==QStringLiteral("ground"))
    {
        canvas->addLine(center.x(),center.y()-15,center.x(),center.y(),pen)->setZValue(4);
        canvas->addLine(center.x()-19,center.y(),center.x()+19,center.y(),pen)->setZValue(4);
        canvas->addLine(center.x()-12,center.y()+6,center.x()+12,center.y()+6,pen)->setZValue(4);
        canvas->addLine(center.x()-5,center.y()+12,center.x()+5,center.y()+12,pen)->setZValue(4);
    }
    else if(family==QStringLiteral("source"))
    {
        QGraphicsEllipseItem* e=canvas->addEllipse(center.x()-16,center.y()-16,32,32,pen,
                                                    QBrush(QColor(235,241,252)));
        e->setZValue(4);
        canvas->addLine(center.x()-7,center.y()-5,center.x()+7,center.y()-5,pen)->setZValue(4);
        canvas->addLine(center.x(),center.y()-12,center.x(),center.y()+2,pen)->setZValue(4);
        canvas->addLine(center.x()-7,center.y()+9,center.x()+7,center.y()+9,pen)->setZValue(4);
    }
    else if(family==QStringLiteral("switch"))
    {
        QGraphicsEllipseItem* a=canvas->addEllipse(center.x()-23,center.y()-3,6,6,pen,QBrush(Qt::white));
        QGraphicsEllipseItem* b=canvas->addEllipse(center.x()+17,center.y()-3,6,6,pen,QBrush(Qt::white));
        a->setZValue(4); b->setZValue(4);
        canvas->addLine(center.x()-17,center.y(),center.x()+11,center.y()-14,pen)->setZValue(4);
    }
}

// V5.1 RC1 — esquemático hierárquico: prioridade funcional, ordem real dos
// terminais lógicos do package e ordenação baricêntrica determinística.
// O algoritmo move SOMENTE desenhos da Vista Física; não altera o circuito.
int uxLayerFor(const UxVisualBlock& block)
{
    const QString family=uxFamily(block.uid);
    if(family==QStringLiteral("source") || family==QStringLiteral("switch")) return 0;
    if(block.matched) return 1;
    if(family==QStringLiteral("resistor")) return 2;
    if(family==QStringLiteral("led")) return 3;
    if(family==QStringLiteral("ground")) return 5;
    if(family==QStringLiteral("node")) return 2; // reajustado conforme os vizinhos
    return 1;
}

QSizeF uxSmartPlacement(QMap<QString,UxVisualBlock>* blocks,
                       const QVector<UxWireRecord>& wires, qreal stepX, qreal stepY)
{
    if(!blocks || blocks->isEmpty()) return QSizeF(800,300);
    QMap<QString,QStringList> neighbors;
    QMap<QString,int> layerById;
    QMap<QString,QVector<qreal>> pinOrder;
    QMap<QString,qreal> rowById;
    for(auto it=blocks->constBegin();it!=blocks->constEnd();++it)
        layerById.insert(it.key(),uxLayerFor(it.value()));

    for(const UxWireRecord& wire : wires)
    {
        if(wire.fromBlock==wire.toBlock || !blocks->contains(wire.fromBlock)
           || !blocks->contains(wire.toBlock)) continue;
        if(!neighbors[wire.fromBlock].contains(wire.toBlock))
            neighbors[wire.fromBlock].append(wire.toBlock);
        if(!neighbors[wire.toBlock].contains(wire.fromBlock))
            neighbors[wire.toBlock].append(wire.fromBlock);
        // Um CI com package válido fornece a ORDEM dos seus terminais.
        // Isso ajuda a alinhar canais repetidos sem pressupor pinos físicos.
        const UxVisualBlock& a=blocks->value(wire.fromBlock);
        const UxVisualBlock& b=blocks->value(wire.toBlock);
        if(a.matched && a.graphic.pins.contains(wire.fromPin) && !b.matched)
        {
            const qreal span=qMax(qreal(1),a.graphic.maxY-a.graphic.minY);
            pinOrder[wire.toBlock].append((a.graphic.pins.value(wire.fromPin).point.y()-a.graphic.minY)/span);
        }
        if(b.matched && b.graphic.pins.contains(wire.toPin) && !a.matched)
        {
            const qreal span=qMax(qreal(1),b.graphic.maxY-b.graphic.minY);
            pinOrder[wire.fromBlock].append((b.graphic.pins.value(wire.toPin).point.y()-b.graphic.minY)/span);
        }
    }
    // Junções ficam junto ao estágio que conectam, evitando uma coluna
    // artificial de nós ao final do esquemático.
    for(auto it=blocks->constBegin();it!=blocks->constEnd();++it)
    {
        if(uxFamily(it.key())!=QStringLiteral("node")) continue;
        QVector<int> adjacent;
        for(const QString& other : neighbors.value(it.key()))
            if(uxFamily(other)!=QStringLiteral("node"))
                adjacent.append(layerById.value(other,2));
        if(!adjacent.isEmpty())
        {
            std::sort(adjacent.begin(),adjacent.end());
            layerById[it.key()]=adjacent.at((adjacent.size()-1)/2);
        }
    }
    QMap<int,QStringList> layers;
    for(auto it=blocks->constBegin();it!=blocks->constEnd();++it)
        layers[layerById.value(it.key(),1)].append(it.key());

    for(auto it=layers.begin();it!=layers.end();++it)
    {
        QStringList& members=it.value();
        std::stable_sort(members.begin(),members.end(),[&pinOrder](const QString& a,const QString& b){
            const QVector<qreal> aa=pinOrder.value(a), bb=pinOrder.value(b);
            if(aa.isEmpty() && bb.isEmpty()) return a<b;
            if(aa.isEmpty()) return false;
            if(bb.isEmpty()) return true;
            qreal sa=0,sb=0;
            for(qreal x:aa)sa+=x;
            for(qreal x:bb)sb+=x;
            return sa/aa.size()<sb/bb.size();
        });
        for(int i=0;i<members.size();++i) rowById[members.at(i)]=i;
    }
    const QList<int> columns=layers.keys();
    // Passes para a direita/esquerda. Empates permanecem estáveis.
    for(int pass=0;pass<10;++pass)
    {
        const bool forward=(pass%2)==0;
        for(int index=0;index<columns.size();++index)
        {
            const int layer=columns.at(forward?index:columns.size()-index-1);
            QStringList members=layers.value(layer);
            if(members.size()<2) continue;
            QMap<QString,qreal> scores;
            for(const QString& uid:members)
            {
                qreal sum=0, weight=0;
                for(const QString& n:neighbors.value(uid))
                {
                    if(layerById.value(n,layer)==layer) continue;
                    sum+=rowById.value(n)*2.0;
                    weight+=2.0;
                }
                const QVector<qreal> anchors=pinOrder.value(uid);
                for(qreal p:anchors)
                {
                    sum+=qBound(qreal(0),p,qreal(1))*qMax(1,members.size()-1)*3.0;
                    weight+=3.0;
                }
                scores.insert(uid,weight>0?sum/weight:rowById.value(uid));
            }
            std::stable_sort(members.begin(),members.end(),[&scores](const QString& a,const QString& b){
                return scores.value(a)<scores.value(b);
            });
            layers[layer]=members;
            for(int i=0;i<members.size();++i)rowById[members.at(i)]=i;
        }
    }
    int maxRows=1;
    for(auto it=layers.constBegin();it!=layers.constEnd();++it)
        maxRows=qMax(maxRows,it.value().size());
    const qreal startX=48.0, startY=120.0;
    int columnIndex=0;
    for(auto it=layers.constBegin();it!=layers.constEnd();++it,++columnIndex)
    {
        const QStringList members=it.value();
        const qreal centering=(maxRows-members.size())*stepY*0.5;
        for(int i=0;i<members.size();++i)
        {
            UxVisualBlock& block=(*blocks)[members.at(i)];
            const QPointF target(startX+columnIndex*stepX,startY+centering+i*stepY);
            const QPointF delta=target-block.cell.topLeft();
            block.cell.translate(delta);
            block.body.translate(delta);
            block.origin+=delta;
            for(auto pin=block.terminalPoints.begin();pin!=block.terminalPoints.end();++pin)
                pin.value()+=delta;
        }
    }
    return QSizeF(startX+(columns.size()+1)*stepX,startY+(maxRows+1)*stepY+75);
}

// V5.1 RC1 — candidatos retangulares com detecção de obstáculos.
// Cada segmento é visual; a conectividade permanece a lista de Connectors.
QPointF uxWireEscape(const QPointF& pin,const QRectF& body)
{
    const qreal margin=10.0;
    if(pin.x()<=body.left()+margin) return pin+QPointF(-24,0);
    if(pin.x()>=body.right()-margin) return pin+QPointF(24,0);
    if(pin.y()<=body.top()+margin) return pin+QPointF(0,-24);
    if(pin.y()>=body.bottom()-margin) return pin+QPointF(0,24);
    const qreal l=qAbs(pin.x()-body.left()), r=qAbs(pin.x()-body.right());
    const qreal t=qAbs(pin.y()-body.top()), b=qAbs(pin.y()-body.bottom());
    const qreal small=qMin(qMin(l,r),qMin(t,b));
    if(small==l) return QPointF(body.left()-24,pin.y());
    if(small==r) return QPointF(body.right()+24,pin.y());
    if(small==t) return QPointF(pin.x(),body.top()-24);
    return QPointF(pin.x(),body.bottom()+24);
}

bool uxHitsBody(const QPointF& a,const QPointF& b,const QRectF& body)
{
    // Todas as rotas candidatas são ortogonais.
    const QRectF r=body.adjusted(-11,-11,11,11);
    if(qAbs(a.x()-b.x())<0.01)
        return a.x()>r.left() && a.x()<r.right()
               && qMax(a.y(),b.y())>r.top() && qMin(a.y(),b.y())<r.bottom();
    if(qAbs(a.y()-b.y())<0.01)
        return a.y()>r.top() && a.y()<r.bottom()
               && qMax(a.x(),b.x())>r.left() && qMin(a.x(),b.x())<r.right();
    return true;
}

qreal uxRouteCost(const QVector<QPointF>& pts,const QVector<QRectF>& obstacles,
                  const QVector<QLineF>& occupied)
{
    qreal score=0;
    int bends=0;
    for(int i=1;i<pts.size();++i)
    {
        const QPointF a=pts.at(i-1), b=pts.at(i);
        const qreal length=qAbs(a.x()-b.x())+qAbs(a.y()-b.y());
        if(length<0.1) continue;
        score+=length;
        for(const QRectF& body:obstacles)
            if(uxHitsBody(a,b,body)) score+=100000.0;
        const QLineF seg(a,b);
        for(const QLineF& old:occupied)
        {
            QPointF hit;
            if(seg.intersect(old,&hit)!=QLineF::BoundedIntersection) continue;
            // Conexões que se encontram perto de um terminal não são penalizadas.
            if(QLineF(hit,pts.first()).length()<6 ||
               QLineF(hit,pts.last()).length()<6) continue;
            const bool overlap=(qAbs(a.x()-b.x())<0.1 && qAbs(old.x1()-old.x2())<0.1
                               && qAbs(a.x()-old.x1())<0.1)
                            || (qAbs(a.y()-b.y())<0.1 && qAbs(old.y1()-old.y2())<0.1
                                && qAbs(a.y()-old.y1())<0.1);
            score+=overlap?12.0:44.0;
        }
        if(i>=2)
        {
            const QPointF prev=pts.at(i-2);
            const bool turn=(qAbs(prev.x()-a.x())<0.1)!=(qAbs(a.x()-b.x())<0.1);
            if(turn)++bends;
        }
    }
    return score+18.0*bends;
}

QGraphicsPathItem* uxSmartWire(QGraphicsScene* canvas,
                               const UxWireRecord& record,
                               const QPointF& from,const QPointF& to,
                               const QRectF& fromBody,const QRectF& toBody,
                               const QVector<QRectF>& allBodies,
                               QVector<QLineF>* occupied,const QPen& pen)
{
    const QPointF a=uxWireEscape(from,fromBody);
    const QPointF b=uxWireEscape(to,toBody);
    QVector<QRectF> obstacles;
    for(const QRectF& body:allBodies)
        if(body!=fromBody && body!=toBody) obstacles.append(body);
    QVector<QVector<QPointF>> candidates;
    candidates.append(QVector<QPointF>{from,a,QPointF(b.x(),a.y()),b,to});
    candidates.append(QVector<QPointF>{from,a,QPointF(a.x(),b.y()),b,to});
    // Desviar acima/abaixo ou à esquerda/direita dos blocos, usando
    // faixas deslocadas para permitir fios paralelos sem sobreposição.
    qreal top=qMin(fromBody.top(),toBody.top());
    qreal bottom=qMax(fromBody.bottom(),toBody.bottom());
    qreal left=qMin(fromBody.left(),toBody.left());
    qreal right=qMax(fromBody.right(),toBody.right());
    for(const QRectF& body:obstacles)
    {
        top=qMin(top,body.top()); bottom=qMax(bottom,body.bottom());
        left=qMin(left,body.left()); right=qMax(right,body.right());
    }
    for(int k=0;k<8;++k)
    {
        const qreal dy=35.0+k*19.0;
        const qreal dx=35.0+k*19.0;
        const qreal above=top-dy, below=bottom+dy;
        const qreal toLeft=left-dx,toRight=right+dx;
        candidates.append(QVector<QPointF>{from,a,QPointF(a.x(),above),QPointF(b.x(),above),b,to});
        candidates.append(QVector<QPointF>{from,a,QPointF(a.x(),below),QPointF(b.x(),below),b,to});
        candidates.append(QVector<QPointF>{from,a,QPointF(toLeft,a.y()),QPointF(toLeft,b.y()),b,to});
        candidates.append(QVector<QPointF>{from,a,QPointF(toRight,a.y()),QPointF(toRight,b.y()),b,to});
    }
    // Corredores entre a origem e o destino, com afastamentos graduais.
    for(int k=-5;k<=5;++k)
    {
        const qreal midX=(a.x()+b.x())/2.0+k*20.0;
        const qreal midY=(a.y()+b.y())/2.0+k*20.0;
        candidates.append(QVector<QPointF>{from,a,QPointF(midX,a.y()),QPointF(midX,b.y()),b,to});
        candidates.append(QVector<QPointF>{from,a,QPointF(a.x(),midY),QPointF(b.x(),midY),b,to});
    }
    QVector<QPointF> best;
    qreal bestCost=1e30;
    const QVector<QLineF> empty;
    const QVector<QLineF>& already=occupied?*occupied:empty;
    for(const QVector<QPointF>& candidate:candidates)
    {
        const qreal cost=uxRouteCost(candidate,obstacles,already);
        if(cost<bestCost){bestCost=cost;best=candidate;}
    }
    QPainterPath path(from);
    for(int i=1;i<best.size();++i)
    {
        if(QLineF(best.at(i-1),best.at(i)).length()<0.1)continue;
        path.lineTo(best.at(i));
        if(occupied)occupied->append(QLineF(best.at(i-1),best.at(i)));
    }
    QGraphicsPathItem* item=canvas->addPath(path,pen);
    item->setToolTip(record.uid+QStringLiteral(": ")+record.origin+
                     QStringLiteral(" → ")+record.destination+
                     QStringLiteral("\nRota ortogonal ilustrativa; não é instrução de montagem."));
    item->setData(0,QStringLiteral("uxwire:")+record.uid);
    item->setZValue(0);
    return item;
}

// A seleção da tabela destaca o trecho correspondente sem tocar nos fios do circuito.
void uxHighlightWire(QGraphicsScene* canvas,const QString& uid)
{
    if(!canvas) return;
    const QPen normal(QColor(70,117,174,155),2.0);
    const QPen highlighted(QColor(220,105,33),4.0);
    for(QGraphicsItem* item : canvas->items())
    {
        const QString tag=item->data(0).toString();
        if(!tag.startsWith(QStringLiteral("uxwire:"))) continue;
        const bool active=!uid.isEmpty() && tag.mid(7)==uid;
        if(auto* path=dynamic_cast<QGraphicsPathItem*>(item))
            path->setPen(active?highlighted:normal);
        else if(auto* line=dynamic_cast<QGraphicsLineItem*>(item))
            line->setPen(active?highlighted:normal);
        item->setZValue(active?7:0);
    }
}

// Apenas diagnostico visual: os fios continuam vindo da V3.
void uxRenderPackageMap(QGraphicsScene* canvas, const QVector<UxWireRecord>& wires,
                        QLabel* summary, int totalComp, int totalNodes, bool smartLayout)
{
    canvas->clear();
    canvas->setBackgroundBrush(QColor(247,249,252));
    if(wires.isEmpty())
    {
        QGraphicsTextItem* notice=canvas->addText(QStringLiteral("Nenhuma conexão concluída neste circuito."));
        notice->setPos(20,20);
        canvas->setSceneRect(0,0,800,220);
        return;
    }
    // Normalizar SOMENTE o mapa experimental: a tabela e o mapa V3 nao mudam.
    // Ex.: Tunnel 74HC00-7-1A -> componente 74HC00-7, terminal 1A.
    QMap<QString,QStringList> connected;
    QMap<QString,Component*> components;
    QVector<UxWireRecord> visualWires;
    visualWires.reserve(wires.size());
    for(const UxWireRecord& r : wires)
    {
        UxWireRecord v=r;
        Component* a=uxVisualOwner(r.fromReference);
        Component* b=uxVisualOwner(r.toReference);
        if(a)
        {
            v.fromBlock=a->getUid();
            v.fromPin=uxShortPin(r.fromReference,v.fromBlock);
            components.insert(v.fromBlock,a);
        }
        if(b)
        {
            v.toBlock=b->getUid();
            v.toPin=uxShortPin(r.toReference,v.toBlock);
            components.insert(v.toBlock,b);
        }
        if(!connected[v.fromBlock].contains(v.fromPin)) connected[v.fromBlock].append(v.fromPin);
        if(!connected[v.toBlock].contains(v.toPin)) connected[v.toBlock].append(v.toPin);
        visualWires.append(v);
    }
    const QMultiMap<QString,QString> catalog=uxPackageIndex();
    const QList<QString> names=connected.keys();
    const int maxBlocks=48;
    const int count=qMin(names.size(),maxBlocks);
    const int cols=3; // grade original V4.4 se organizacao automatica estiver desligada
    const qreal stepX=smartLayout?355.0:440.0;
    const qreal stepY=smartLayout?214.0:310.0;
    const qreal cellW=smartLayout?320.0:398.0;
    const qreal cellH=smartLayout?188.0:276.0;
    QMap<QString,UxVisualBlock> blocks;
    int resolved=0;
    for(int i=0;i<count;++i)
    {
        const QString uid=names.at(i);
        UxVisualBlock block;
        block.uid=uid;
        block.visualPins=connected.value(uid);
        block.cell=QRectF(25+(i%cols)*stepX,50+(i/cols)*stepY,cellW,cellH);
        if(components.contains(uid))
        {
            block.graphic=uxResolvePackage(components.value(uid),connected.value(uid),catalog);
            block.matched=block.graphic.valid;
        }
        if(block.matched)
        {
            ++resolved;
            const qreal dx=qMax(qreal(1),block.graphic.maxX-block.graphic.minX);
            const qreal dy=qMax(qreal(1),block.graphic.maxY-block.graphic.minY);
            const qreal factor=qMin(qreal(3.4),qMin((cellW-44)/dx,(cellH-72)/dy));
            block.scale=factor;
            // Centralizar a geometria completa (corpo + terminais externos).
            block.origin=block.cell.topLeft()+QPointF((cellW-dx*factor)/2,32);
            block.body=QRectF(block.origin+QPointF(-block.graphic.minX*factor,-block.graphic.minY*factor),
                              QSizeF(block.graphic.width*factor,block.graphic.height*factor));
            for(auto p=block.graphic.pins.constBegin();p!=block.graphic.pins.constEnd();++p)
            {
                const QPointF at=block.origin + QPointF((p->point.x()-block.graphic.minX)*factor,
                                                         (p->point.y()-block.graphic.minY)*factor);
                block.terminalPoints.insert(p.key(),at);
            }
        }
        else
        {
            const QString family=uxFamily(uid);
            if(family==QStringLiteral("node"))
            {
                block.body=QRectF(block.cell.center().x()-13,block.cell.center().y()-13,26,26);
                for(const QString& pin : block.visualPins)
                    block.terminalPoints.insert(pin,block.body.center());
            }
            else
            {
                const int perSide=qMax(1,(block.visualPins.size()+1)/2);
                const bool compact=smartLayout && family!=QStringLiteral("generic");
                const qreal boxH=compact ? qMax(qreal(74),qreal(45+perSide*20))
                                         : qMin(qreal(190),qMax(qreal(94),qreal(32+perSide*30)));
                const qreal boxW=compact ? 152.0 : cellW-112.0;
                block.body=QRectF(block.cell.center().x()-boxW/2,
                                  block.cell.center().y()-boxH/2,boxW,boxH);
                for(int j=0;j<block.visualPins.size();++j)
                {
                    const bool left=(j%2==0);
                    const int sideCount=left?(block.visualPins.size()+1)/2:block.visualPins.size()/2;
                    const int sideIndex=j/2;
                    const qreal y=block.body.top()+(sideIndex+1)*boxH/(sideCount+1);
                    const QPointF at(left?block.body.left():block.body.right(),y);
                    block.terminalPoints.insert(block.visualPins.at(j),at);
                }
            }
            block.origin=block.body.topLeft();
        }
        blocks.insert(uid,block);
    }
    const QSizeF smartSize=smartLayout ? uxSmartPlacement(&blocks,visualWires,stepX,stepY)
                                       : QSizeF();
    QGraphicsTextItem* legend=canvas->addText(
      QStringLiteral("Representação esquemática: packages validados por IDs + símbolos gerados por família. "
                     "Não utilizar como referência de pinagem física."));
    legend->setDefaultTextColor(QColor(150,85,41));
    legend->setPos(25,8);
    int drawn=0;
    const QPen wirePen(QColor(70,117,174,155),2.0);
    QVector<QRectF> obstacles;
    QVector<QLineF> occupied;
    if(smartLayout)
        for(auto it=blocks.constBegin();it!=blocks.constEnd();++it)
            if(uxFamily(it.key())!=QStringLiteral("node")) obstacles.append(it.value().body);
    for(const UxWireRecord& r : visualWires)
    {
        if(drawn>=180) break;
        if(!blocks.contains(r.fromBlock) || !blocks.contains(r.toBlock)) continue;
        const UxVisualBlock& a=blocks.value(r.fromBlock);
        const UxVisualBlock& b=blocks.value(r.toBlock);
        const QPointF from=a.terminalPoints.value(r.fromPin,a.body.center());
        const QPointF to=b.terminalPoints.value(r.toPin,b.body.center());
        if(smartLayout)
            uxSmartWire(canvas,r,from,to,a.body,b.body,obstacles,&occupied,wirePen);
        else
        {
            QGraphicsLineItem* line=canvas->addLine(QLineF(from,to),wirePen);
            line->setToolTip(r.uid+QStringLiteral(": ")+r.origin+QStringLiteral(" → ")+r.destination);
            line->setData(0,QStringLiteral("uxwire:")+r.uid);
        }
        ++drawn;
    }
    for(auto it=blocks.constBegin();it!=blocks.constEnd();++it)
    {
        const UxVisualBlock& block=it.value();
        if(block.matched)
        {
            uxDrawPackage(canvas,block);
            if(!smartLayout)
            {
                QGraphicsTextItem* status=canvas->addText(QStringLiteral(".package: IDs conferidos"));
                status->setDefaultTextColor(QColor(29,110,90));
                status->setPos(block.cell.left()+7,block.cell.bottom()-27);
                status->setZValue(5);
            }
        }
        else
        {
            const QString family=uxFamily(block.uid);
            if(family==QStringLiteral("node"))
            {
                QGraphicsEllipseItem* dot=canvas->addEllipse(block.body,
                                          QPen(QColor(40,113,83),1.5),QBrush(QColor(204,236,214)));
                dot->setZValue(4);
                dot->setToolTip(QStringLiteral("Junção elétrica; IDs da topologia original preservados"));
                QGraphicsSimpleTextItem* name=canvas->addSimpleText(block.uid);
                QFont f=name->font();f.setPixelSize(11);name->setFont(f);
                name->setBrush(QColor(42,99,67));
                name->setPos(block.body.center().x()-name->boundingRect().width()/2,
                             block.body.top()-22);
                name->setZValue(5);
                continue;
            }
            const bool compact=smartLayout && family!=QStringLiteral("generic");
            if(!compact)
            {
                QGraphicsRectItem* box=canvas->addRect(block.body,QPen(QColor(78,98,123),1.2),
                                                      QBrush(QColor(255,255,255)));
                box->setZValue(2);
                box->setToolTip(QStringLiteral("Símbolo esquemático gerado; não é encapsulamento físico validado"));
            }
            QGraphicsTextItem* name=canvas->addText(block.uid);
            name->setDefaultTextColor(QColor(32,48,69));
            name->setTextWidth(compact?block.body.width()+65:block.body.width()-14);
            name->setPos(block.body.topLeft()+QPointF(compact?-15:7,compact?-14:5));
            name->setZValue(3);
            if(!smartLayout)
            {
                QGraphicsTextItem* pins=canvas->addText(QStringLiteral("Terminais: ")+
                           connected.value(block.uid).mid(0,4).join(QStringLiteral(", ")));
                pins->setDefaultTextColor(QColor(89,101,119));
                QFont f=pins->font(); f.setPixelSize(10); pins->setFont(f);
                pins->setTextWidth(block.body.width()-100);
                pins->setPos(block.body.topLeft()+QPointF(7,39)); pins->setZValue(3);
            }
            uxDrawFamilySymbol(canvas,block.body,family,smartLayout);
            if(compact)
            {
                const QPointF center=block.body.center()+QPointF(0,9);
                const QPen stub(QColor(69,100,132),1.5);
                for(auto p=block.terminalPoints.constBegin();p!=block.terminalPoints.constEnd();++p)
                {
                    const QPointF at=p.value();
                    const qreal side=at.x()<center.x()?-1.0:1.0;
                    const QPointF end(center.x()+side*32.0,center.y());
                    canvas->addLine(QLineF(at,QPointF(end.x(),at.y())),stub)->setZValue(3);
                    canvas->addLine(QLineF(QPointF(end.x(),at.y()),end),stub)->setZValue(3);
                }
            }
            for(auto p=block.terminalPoints.constBegin();p!=block.terminalPoints.constEnd();++p)
            {
                const QPointF at=p.value();
                QGraphicsEllipseItem* dot=canvas->addEllipse(at.x()-2.6,at.y()-2.6,5.2,5.2,
                            QPen(QColor(34,109,98)),QBrush(QColor(52,151,126)));
                dot->setToolTip(QStringLiteral("ID do terminal no esquema: %1; posição apenas ilustrativa")
                                .arg(p.key()));
                dot->setZValue(4);
            }
            if(!smartLayout)
            {
                QGraphicsSimpleTextItem* status=canvas->addSimpleText(
                        QStringLiteral("Símbolo automático · sem pinagem física validada"));
                QFont statusFont=status->font();statusFont.setPixelSize(10);status->setFont(statusFont);
                status->setBrush(QColor(135,91,42));
                status->setPos(block.cell.left()+7,block.cell.bottom()-25);
                status->setZValue(3);
            }
        }
    }
    const int rows=(count+cols-1)/cols;
    if(names.size()>maxBlocks || wires.size()>180)
    {
        QGraphicsTextItem* notice=canvas->addText(QStringLiteral(
          "Limite visual: 48 elementos / 180 fios; a tabela contém todas as ligações."));
        notice->setDefaultTextColor(QColor(160,77,45));
        notice->setPos(25,60+rows*stepY);
    }
    if(smartLayout) canvas->setSceneRect(QRectF(QPointF(0,0),smartSize));
    else canvas->setSceneRect(0,0,40+cols*stepX,130+rows*stepY);
    int symbols=0, generic=0;
    for(auto it=blocks.constBegin();it!=blocks.constEnd();++it)
    {
        if(it.value().matched) continue;
        const QString family=uxFamily(it.key());
        if(family==QStringLiteral("node")) continue;
        if(family==QStringLiteral("generic")) ++generic;
        else ++symbols;
    }
    summary->setText(QStringLiteral("%1 componentes · %2 junções · %3 fios | "
                                   "%4 packages · %5 símbolos automáticos · %6 blocos genéricos")
                 .arg(totalComp).arg(totalNodes).arg(wires.size())
                 .arg(resolved).arg(symbols).arg(generic)
                 + (smartLayout ? QStringLiteral(" | esquemático hierárquico (experimental)") : QString()));
}

void uxRenderWiring( QTableWidget* table, QGraphicsScene* canvas, QLabel* summary, bool showPackages, bool smartLayout )
{
    Circuit* circuit = Circuit::self();
    const QVector<UxWireRecord> wires = uxConnections(circuit);
    table->setRowCount(wires.size());
    for( int i=0; i<wires.size(); ++i )
    {
        const UxWireRecord& r = wires.at(i);
        table->setItem(i, 0, new QTableWidgetItem(r.uid));
        table->setItem(i, 1, new QTableWidgetItem(r.origin));
        table->setItem(i, 2, new QTableWidgetItem(r.destination));
    }
    const int totalComp = circuit ? circuit->compList()->size() : 0;
    const int totalNodes = circuit ? circuit->nodeList()->size() : 0;
    summary->setText(QStringLiteral("%1 componentes · %2 junções · %3 trechos de fio confirmados | Atualizar após editar o circuito")
                     .arg(totalComp).arg(totalNodes).arg(wires.size()));

    if(showPackages)
    {
        uxRenderPackageMap(canvas,wires,summary,totalComp,totalNodes,smartLayout);
        return;
    }

    canvas->clear();
    canvas->setBackgroundBrush( QColor(247, 249, 252) );
    if( wires.isEmpty() )
    {
        QGraphicsTextItem* notice = canvas->addText(QStringLiteral("Nenhuma conexão concluída encontrada neste circuito."));
        notice->setDefaultTextColor( QColor(60, 70, 90) );
        notice->setPos(20, 20);
        canvas->setSceneRect(0, 0, 710, 200);
        return;
    }

    // Os blocos sao genericos. Nunca inferimos numero nem posicao fisica de pinos.
    QMap<QString, QStringList> connectedPins;
    for( const UxWireRecord& r : wires )
    {
        if( !connectedPins[r.fromBlock].contains(r.fromPin) ) connectedPins[r.fromBlock].append(r.fromPin);
        if( !connectedPins[r.toBlock].contains(r.toPin) ) connectedPins[r.toBlock].append(r.toPin);
    }
    const QList<QString> names = connectedPins.keys();
    const int maxBlocks = 48;
    const int count = qMin(names.size(), maxBlocks);
    const int cols = 4;
    const qreal stepX = 222.0;
    const qreal stepY = 122.0;
    const qreal boxW = 182.0;
    const qreal boxH = 66.0;
    QMap<QString, QPointF> points;
    for( int i=0; i<count; ++i )
    {
        int col = i % cols, row = i / cols;
        points.insert(names.at(i), QPointF(25.0 + col*stepX, 30.0 + row*stepY));
    }

    QPen wirePen(QColor(82, 125, 176, 145), 2.0);
    wirePen.setCosmetic(true);
    int drawn = 0;
    for( const UxWireRecord& r : wires )
    {
        if( drawn >= 180 ) break;
        if( !points.contains(r.fromBlock) || !points.contains(r.toBlock) ) continue;
        QPointF a = points.value(r.fromBlock) + QPointF(boxW/2, boxH/2);
        QPointF b = points.value(r.toBlock) + QPointF(boxW/2, boxH/2);
        QGraphicsLineItem* line = canvas->addLine(QLineF(a,b), wirePen);
        line->setToolTip(r.origin + QStringLiteral(" → ") + r.destination);
        line->setData(0,QStringLiteral("uxwire:")+r.uid);
        drawn++;
    }
    for( auto it=points.constBegin(); it!=points.constEnd(); ++it )
    {
        const QPointF where = it.value();
        const bool junction = it.key().startsWith(QStringLiteral("Node-"));
        QGraphicsRectItem* box = canvas->addRect(QRectF(where, QSizeF(boxW,boxH)),
                                    QPen(QColor(67, 91, 120), 1.3),
                                    QBrush(junction ? QColor(235, 248, 232) : QColor(255, 255, 255)));
        box->setZValue(1);
        QGraphicsTextItem* name = canvas->addText(it.key());
        name->setDefaultTextColor(QColor(28, 45, 66));
        name->setPos(where + QPointF(7, 4));
        name->setTextWidth(boxW-12);
        name->setZValue(2);
        QStringList pins = connectedPins.value(it.key());
        QString pinText = pins.mid(0,3).join(QStringLiteral(", "));
        if(pins.size()>3) pinText += QStringLiteral(" …");
        QGraphicsTextItem* pinsText = canvas->addText(QStringLiteral("Terminais: ") + pinText);
        QFont small = pinsText->font(); small.setPointSize(8); pinsText->setFont(small);
        pinsText->setDefaultTextColor(QColor(85, 101, 119));
        pinsText->setPos(where + QPointF(7, 37));
        pinsText->setTextWidth(boxW-12);
        pinsText->setZValue(2);
    }
    const int rows = (count + cols-1) / cols;
    if(names.size()>maxBlocks || wires.size()>180)
    {
        QGraphicsTextItem* notice = canvas->addText(
          QStringLiteral("Mapa limitado a 48 elementos / 180 fios; a tabela exibe todos os trechos."));
        notice->setDefaultTextColor(QColor(145, 70, 44));
        notice->setPos(25, 35 + rows*stepY);
    }
    canvas->setSceneRect(0, 0, 30 + cols*stepX, 105 + rows*stepY);
}
} // namespace SimulIDE UX V4.3 (base V3 preservada)

CircuitWidget* CircuitWidget::m_pSelf = 0l;

CircuitWidget::CircuitWidget( QWidget *parent  )
             : QWidget( parent )
             , m_verticalLayout( this )
             , m_circView( this )
             , m_outPane( this )
             , m_circToolBar( this )
             , m_fileMenu( this )
             , m_infoMenu( this )
{
    setObjectName( "CircuitWidget" );
    m_pSelf = this;

    m_appPropW = NULL;
    m_about = NULL;

    m_verticalLayout.setObjectName( "verticalLayout" );
    m_verticalLayout.setContentsMargins(0, 0, 0, 0);
    m_verticalLayout.setSpacing(0);

    m_verticalLayout.addWidget( &m_circToolBar );

    m_mainSplitter = new QSplitter( this );
    m_mainSplitter->setObjectName("CircuitSplitter");
    m_mainSplitter->setOrientation( Qt::Vertical );
    m_verticalLayout.addWidget( m_mainSplitter );

    m_infoWidget = new InfoWidget( this );
    m_infoWidget->setTargetSpeed( 100 );

    m_panelSplitter = new QSplitter( this );
    m_panelSplitter->setObjectName("Panelplitter");
    m_panelSplitter->setOrientation( Qt::Horizontal );
    m_panelSplitter->addWidget( m_infoWidget );
    m_panelSplitter->addWidget( &m_outPane );
    m_panelSplitter->setSizes( {170, 500} );

    m_mainSplitter->addWidget( &m_circView );
    m_mainSplitter->addWidget( m_panelSplitter );
    m_mainSplitter->setSizes( {500, 100} );

    QFont font( MainWindow::self()->defaultFontName(), 10, QFont::Bold );
    double scale = MainWindow::self()->fontScale();
    font.setPixelSize( 14*scale );
    m_msgLabel = new QLabel( this );
    m_msgLabel->setFont( font );
    m_msgLabel->setMaximumSize( 200*scale, 20*scale );

    createActions();
    updateRecentFileActions();
    createToolBars();

    m_lastCircDir = MainWindow::self()->settings()->value("lastCircDir").toByteArray();
    if( m_lastCircDir.isEmpty() )
    {
        QString appPath = QCoreApplication::applicationDirPath();
        m_lastCircDir = appPath + "./data/examples";
    }
    newCircuit();
    m_infoWidget->setRate();
}
CircuitWidget::~CircuitWidget() { }

void CircuitWidget::clear()
{
    if( m_appPropW )
    {
        m_appPropW->setParent( NULL );
        m_appPropW->close();
        m_appPropW->deleteLater();
        m_appPropW = NULL;
    }
    m_circView.clear();
    m_infoWidget->setCircTime( 0 );
}

void CircuitWidget::createActions()
{
    for( int i=0; i<MaxRecentFiles; i++ )
    {
        recentFileActs[i] = new QAction( this );
        recentFileActs[i]->setVisible( false );
        connect( recentFileActs[i], &QAction::triggered,
                 this,              &CircuitWidget::openRecentFile, Qt::UniqueConnection );
    }

    newCircAct = new QAction( QIcon(":/new.svg"), tr("New C&ircuit\tCtrl+N"), this);
    newCircAct->setStatusTip( tr("Create a new Circuit"));
    connect( newCircAct, &QAction::triggered,
                   this, &CircuitWidget::newCircuit, Qt::UniqueConnection );

    openCircAct = new QAction( QIcon(":/open.svg"), tr("&Open Circuit\tCtrl+O"), this);
    openCircAct->setStatusTip( tr("Open an existing Circuit"));
    connect( openCircAct, &QAction::triggered,
                    this, &CircuitWidget::openCirc, Qt::UniqueConnection );

    saveCircAct = new QAction( QIcon(":/save.svg"), tr("&Save Circuit\tCtrl+S"), this);
    saveCircAct->setStatusTip( tr("Save the Circuit to disk"));
    connect( saveCircAct, &QAction::triggered,
                    this, QOverload<>::of(&CircuitWidget::saveCirc), Qt::UniqueConnection );

    saveCircAsAct = new QAction( QIcon(":/saveas.svg"),tr("Save Circuit &As...\tCtrl+Shift+S"), this);
    saveCircAsAct->setStatusTip( tr("Save the Circuit under a new name"));
    connect( saveCircAsAct, &QAction::triggered,
                      this, &CircuitWidget::saveCircAs, Qt::UniqueConnection );

    zoomFitAct = new QAction( QIcon(":/zoomfit.svg"),tr("Zoom to fit"), this);
    zoomFitAct->setStatusTip( tr("Zoom Circuit to fit all components"));
    connect( zoomFitAct, &QAction::triggered,
            CircuitView::self(), &CircuitView::zoomToFit, Qt::UniqueConnection );

    zoomSelAct = new QAction( QIcon(":/zoomsel.svg"),tr("Zoom to selected"), this);
    zoomSelAct->setStatusTip( tr("Zoom Circuit to fit all selected components"));
    connect( zoomSelAct, &QAction::triggered,
            CircuitView::self(), &CircuitView::zoomSelected, Qt::UniqueConnection );

    zoomOneAct = new QAction( QIcon(":/zoomone.svg"),tr("Zoom to Scale 1"), this);
    zoomOneAct->setStatusTip( tr("Zoom Circuit to Scale 1:1"));
    connect( zoomOneAct, &QAction::triggered,
             CircuitView::self(), &CircuitView::zoomOne, Qt::UniqueConnection );

    powerCircAct = new QAction( QIcon(":/poweroff.png"),tr("Start Simulation"), this);
    powerCircAct->setStatusTip(tr("Start Simulation"));
    powerCircAct->setIconText("Off");
    connect( powerCircAct, &QAction::triggered,
                     this, &CircuitWidget::powerCirc, Qt::UniqueConnection );

    pauseSimAct = new QAction( QIcon(":/pausesim.png"),tr("Pause Simulation"), this);
    pauseSimAct->setStatusTip(tr("Pause Simulation"));
    connect( pauseSimAct, &QAction::triggered,
             this, &CircuitWidget::pauseCirc, Qt::UniqueConnection );

    settAppAct = new QAction( QIcon(":/config.svg"),tr("Settings"), this);
    settAppAct->setStatusTip(tr("Settings"));
    connect( settAppAct, &QAction::triggered,
                   this, &CircuitWidget::settApp, Qt::UniqueConnection );

    m_uxGradeAct = new QAction( uxGridIcon(), tr("Grade"), this );
    m_uxGradeAct->setObjectName(QStringLiteral("SIMULIDE_UX_GradeToggle"));
    m_uxGradeAct->setCheckable(true);
    m_uxGradeAct->setToolTip(tr("Mostrar / ocultar Grade (Ctrl+G)"));
    m_uxGradeAct->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_G));
    m_uxGradeAct->setShortcutContext(Qt::WindowShortcut);
    connect(m_uxGradeAct, &QAction::toggled, this, [](bool checked) {
        if(Circuit::self()) Circuit::self()->setDrawGrid(checked);
    });

    m_uxPhysicalAct = new QAction(uxWiringIcon(), tr("Conferir ligações"), this);
    m_uxPhysicalAct->setObjectName(QStringLiteral("SIMULIDE_UX_VistaFisica"));
    m_uxPhysicalAct->setToolTip(tr("Conferir conexões e localizar fios no editor nativo"));
    connect(m_uxPhysicalAct, &QAction::triggered,
            this, &CircuitWidget::showUxPhysical);

    infoAct = new QAction( QIcon(":/help.svg"),tr("SimulIDE Website"), this);
    infoAct->setStatusTip(tr("SimulIDE Website"));
    connect( infoAct, &QAction::triggered,
                this, &CircuitWidget::openInfo, Qt::UniqueConnection );
    
    aboutAct = new QAction( QIcon(":/about.svg"),tr("About SimulIDE"), this);
    aboutAct->setStatusTip(tr("About SimulIDE"));
    connect( aboutAct, &QAction::triggered,
                 this, &CircuitWidget::about, Qt::UniqueConnection );
    
    aboutQtAct = new QAction( QIcon(":/about.svg"),tr("About Qt"), this);
    aboutQtAct->setStatusTip(tr("About Qt"));
    connect( aboutQtAct, &QAction::triggered,
                   qApp, &QApplication::aboutQt, Qt::UniqueConnection );
}

void CircuitWidget::createToolBars()
{
    m_circToolBar.setObjectName( "m_circToolBar" );

    double fs = MainWindow::self()->fontScale()*20;
    m_circToolBar.setIconSize( QSize( fs, fs ) );

    m_circToolBar.addAction( settAppAct );
    m_circToolBar.addAction( m_uxGradeAct );
    m_circToolBar.addAction( m_uxPhysicalAct );
    QWidget* spacer = new QWidget();
    spacer->setFixedWidth( 15 );
    m_circToolBar.addWidget( spacer );
    m_circToolBar.addSeparator();//..........................

    for( int i=0; i<MaxRecentFiles; i++ ) m_fileMenu.addAction( recentFileActs[i] );
    QToolButton* fileButton = new QToolButton( this );
    fileButton->setToolTip( tr("Last Circuits") );
    fileButton->setMenu( &m_fileMenu );
    fileButton->setIcon( QIcon(":/lastfiles.svg") );
    fileButton->setPopupMode( QToolButton::InstantPopup );
    m_circToolBar.addWidget( fileButton );

    m_circToolBar.addAction( newCircAct );

    m_circToolBar.addAction( openCircAct );
    m_circToolBar.addAction( saveCircAct );
    m_circToolBar.addAction( saveCircAsAct );
    spacer = new QWidget();
    spacer->setFixedWidth( 15 );
    m_circToolBar.addWidget( spacer );
    m_circToolBar.addSeparator();//..........................

    m_circToolBar.addAction( zoomFitAct );
    m_circToolBar.addAction( zoomSelAct );
    m_circToolBar.addAction( zoomOneAct );
    spacer = new QWidget();
    spacer->setFixedWidth( 20 );
    m_circToolBar.addWidget( spacer );
    m_circToolBar.addSeparator();//..........................

    m_circToolBar.addAction( powerCircAct );
    m_circToolBar.addAction( pauseSimAct );
    m_circToolBar.addSeparator();//..........................

    spacer = new QWidget();
    spacer->setFixedWidth( 15 );
    m_circToolBar.addWidget( spacer );
    m_circToolBar.addWidget( m_msgLabel );

    spacer = new QWidget( this );
    spacer->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Preferred );
    spacer->setVisible( true );
    m_circToolBar.addWidget( spacer );

    m_infoMenu.addAction( infoAct );
    m_infoMenu.addAction( aboutAct );
    m_infoMenu.addAction( aboutQtAct );

    QToolButton* infoButton = new QToolButton( this );
    infoButton->setToolTip( tr("Info") );
    infoButton->setMenu( &m_infoMenu );
    infoButton->setIcon( QIcon(":/help.svg") );
    infoButton->setPopupMode( QToolButton::InstantPopup );
    m_circToolBar.addWidget( infoButton );
    
    m_circToolBar.addSeparator();//..........................
}

void CircuitWidget::showUxPhysical()
{
    if(m_uxPhysicalWindow)
    {
        m_uxPhysicalWindow->show();
        m_uxPhysicalWindow->raise();
        m_uxPhysicalWindow->activateWindow();
        return;
    }
    QDialog* dialog = new QDialog(this, Qt::Window);
    m_uxPhysicalWindow = dialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(tr("SimulIDE UX Pro V5.2 - Conferência de ligações"));
    dialog->resize(1020, 690);
    dialog->setMinimumSize(750, 520);

    QVBoxLayout* layout = new QVBoxLayout(dialog);
    QLabel* header = new QLabel(tr("Painel de conexões · edição no esquema nativo"),dialog);
    QFont font = header->font(); font.setPointSize(font.pointSize()+2); font.setBold(true);
    header->setFont(font);
    layout->addWidget(header);
    QLabel* warning = new QLabel(tr("Edite os símbolos e os fios diretamente no circuito principal: o SimulIDE já mantém "
                                  "as conexões ao mover componentes. Este painel serve para conferir o netlist. "
                                  "Desenhos .package não garantem pinagem física."),dialog);
    warning->setWordWrap(true);
    layout->addWidget(warning);
    QLabel* summary = new QLabel(dialog);
    layout->addWidget(summary);

    QHBoxLayout* commands = new QHBoxLayout();
    QPushButton* editNative = new QPushButton(tr("Editar no circuito"),dialog);
    QPushButton* jumpWire = new QPushButton(tr("Localizar fio selecionado"),dialog);
    QPushButton* howTo = new QPushButton(tr("Como editar"),dialog);
    jumpWire->setEnabled(false);
    QPushButton* refresh = new QPushButton(tr("Atualizar ligações"),dialog);
    QPushButton* copy = new QPushButton(tr("Copiar tabela"),dialog);
    QCheckBox* packages = new QCheckBox(tr("Usar packages (experimental)"),dialog);
    packages->setChecked(true);
    packages->setToolTip(tr("Associa somente .package de nome exato com IDs de terminais únicos. "
                            "Não garante pinagem física."));
    QCheckBox* smartLayout = new QCheckBox(tr("Layout automático antigo (beta)"),dialog);
    smartLayout->setChecked(false);
    smartLayout->setToolTip(tr("Apenas comparação experimental. Para editar com fidelidade use o esquema nativo."));
    QPushButton* toggleTable = new QPushButton(tr("Ocultar tabela"),dialog);
    QPushButton* zoomOut = new QPushButton(QStringLiteral("−"),dialog);
    QPushButton* zoomIn = new QPushButton(QStringLiteral("+"),dialog);
    QPushButton* zoomReset = new QPushButton(tr("100%"),dialog);
    QPushButton* zoomFit = new QPushButton(tr("Enquadrar"),dialog);
    QLabel* zoomLevel = new QLabel(QStringLiteral("100%"),dialog);
    zoomOut->setToolTip(tr("Reduzir zoom do mapa"));
    zoomIn->setToolTip(tr("Ampliar zoom do mapa"));
    zoomReset->setToolTip(tr("Voltar ao tamanho original (100%)"));
    zoomFit->setToolTip(tr("Enquadrar todo o mapa na área visível"));
    zoomLevel->setMinimumWidth(42);
    zoomLevel->setAlignment(Qt::AlignCenter);
    zoomIn->setFixedWidth(28);
    zoomOut->setFixedWidth(28);
    commands->addWidget(editNative);
    commands->addWidget(jumpWire);
    commands->addWidget(howTo);
    commands->addWidget(refresh);
    commands->addWidget(copy);
    commands->addWidget(toggleTable);
    commands->addWidget(packages);
    commands->addWidget(smartLayout);
    commands->addStretch();
    commands->addWidget(zoomOut);
    commands->addWidget(zoomLevel);
    commands->addWidget(zoomIn);
    commands->addWidget(zoomReset);
    commands->addWidget(zoomFit);
    layout->addLayout(commands);

    QSplitter* split = new QSplitter(Qt::Vertical,dialog);
    QGraphicsScene* scene = new QGraphicsScene(split);
    UxPhysicalZoomView* view = new UxPhysicalZoomView(scene,split);
    view->setZoomIndicator(zoomLevel);
    view->setRenderHint(QPainter::Antialiasing,true);
    view->setDragMode(QGraphicsView::ScrollHandDrag);
    view->setToolTip(tr("Arraste para navegar; Ctrl + roda do mouse para ampliar ou reduzir."));
    split->addWidget(view);
    split->setChildrenCollapsible(false);
    connect(zoomIn,&QPushButton::clicked,dialog,[view](){ view->zoomBy(1.2); });
    connect(zoomOut,&QPushButton::clicked,dialog,[view](){ view->zoomBy(1.0/1.2); });
    connect(zoomReset,&QPushButton::clicked,dialog,[view](){ view->zoomOriginal(); });
    connect(zoomFit,&QPushButton::clicked,dialog,[view](){ view->zoomFit(); });

    QTableWidget* table = new QTableWidget(split);
    table->setColumnCount(3);
    table->setHorizontalHeaderLabels(QStringList() << tr("Fio") << tr("Origem (pino do esquema)")
                                   << tr("Destino (pino do esquema)"));
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
    split->addWidget(table);
    split->setStretchFactor(0,4);
    split->setStretchFactor(1,1);
    split->setSizes(QList<int>() << 510 << 150);
    layout->addWidget(split,1);
    connect(toggleTable,&QPushButton::clicked,dialog,[table,toggleTable]() {
        const bool visible=table->isVisible();
        table->setVisible(!visible);
        toggleTable->setText(visible ? QObject::tr("Mostrar tabela") : QObject::tr("Ocultar tabela"));
    });

    QLabel* bottom = new QLabel(tr("Fluxo profissional: editar no circuito original → salvar .sim1 → abrir este painel → atualizar ligações. "
                                  "O layout automático antigo permanece opcional, mas não substitui o esquema nativo."),dialog);
    bottom->setWordWrap(true);
    layout->addWidget(bottom);

    auto render = [table,scene,summary,packages,smartLayout]() {
        uxRenderWiring(table,scene,summary,packages->isChecked(),smartLayout->isChecked());
        if(table->currentRow()>=0 && table->item(table->currentRow(),0))
            uxHighlightWire(scene,table->item(table->currentRow(),0)->text());
    };
    connect(refresh,&QPushButton::clicked,dialog,render);
    connect(packages,&QCheckBox::toggled,dialog,[render,smartLayout](bool enabled){
        smartLayout->setEnabled(enabled); render();
    });
    connect(smartLayout,&QCheckBox::toggled,dialog,[render,view](bool){
        render(); view->zoomFit();
    });
    connect(table,&QTableWidget::cellClicked,dialog,[table,scene,jumpWire](int row,int){
        const bool selected=(row>=0 && table->item(row,0));
        jumpWire->setEnabled(selected);
        if(selected) uxHighlightWire(scene,table->item(row,0)->text());
    });
    connect(editNative,&QPushButton::clicked,dialog,[this,dialog](){
        dialog->close();
        m_circView.setFocus(Qt::OtherFocusReason);
    });
    connect(jumpWire,&QPushButton::clicked,dialog,[this,dialog,table](){
        const int row=table->currentRow();
        if(row<0 || !table->item(row,0)) return;
        Circuit* circuit=Circuit::self();
        if(!circuit) return;
        const QString wireId=table->item(row,0)->text();
        circuit->clearSelection();
        bool found=false;
        for(Connector* connector : *circuit->conList())
        {
            if(!connector || connector->getUid()!=wireId) continue;
            for(ConnectorLine* segment : *connector->lineList())
            {
                if(segment && segment->isVisible())
                {
                    segment->setSelected(true);
                    found=true;
                }
            }
            break;
        }
        if(!found)
        {
            QMessageBox::information(dialog,tr("Fio não localizado"),
                                     tr("A conexão pode ter sido alterada. Clique em Atualizar ligações e tente novamente."));
            return;
        }
        dialog->close();
        m_circView.setFocus(Qt::OtherFocusReason);
        m_circView.zoomSelected();
    });
    connect(howTo,&QPushButton::clicked,dialog,[dialog](){
        QMessageBox::information(dialog,tr("Editor nativo do SimulIDE"),
            tr("COMPONENTES\n"
               "• Clique e arraste um componente para reposicionar; os fios associados acompanham a alteração.\n"
               "• Ctrl+clique seleciona vários componentes.\n"
               "• Ctrl+R gira e Ctrl+L espelha o selecionado.\n\n"
               "FIOS\n"
               "• Arraste o segmento com o botão do meio; Shift+arraste um canto para ajustá-lo.\n"
               "• Clique em um terminal e depois em outro para ligar.\n\n"
               "NAVEGAÇÃO E ARQUIVOS\n"
               "• Roda: zoom. Botão do meio no fundo: navegar.\n"
               "• Ctrl+Z: desfazer. Ctrl+Y: refazer. Ctrl+S: salvar .sim1.\n"
               "• Para exportar uma imagem, clique com o botão direito no fundo do circuito.\n\n"
               "Faça a edição no circuito principal. Este painel é apenas um relatório independente."));
    });
    connect(copy,&QPushButton::clicked,dialog,[table]() {
        QString lines = QStringLiteral("Fio\tOrigem\tDestino\n");
        for(int i=0;i<table->rowCount();++i)
        {
            for(int j=0;j<3;++j)
            {
                if(j) lines += QLatin1Char('\t');
                QTableWidgetItem* cell=table->item(i,j);
                if(cell) lines += cell->text();
            }
            lines += QLatin1Char('\n');
        }
        QApplication::clipboard()->setText(lines);
    });
    render();
    dialog->show();
    // Prepara o indicador apos o dimensionamento inicial do QSplitter.
    QTimer::singleShot(0,dialog,[view](){ view->zoomFit(); });
}

bool CircuitWidget::newCircuit()
{
    if( EditorWindow::self() && EditorWindow::self()->debugStarted() ) EditorWindow::self()->stop();
    else if( Simulator::self() ) powerCircOff();
    
    if( MainWindow::self()->windowTitle().endsWith('*') )
    {
        const QMessageBox::StandardButton ret
        = QMessageBox::warning(this, "CircuitWidget::newCircuit",
                               tr("\nCircuit has been modified.\n"
                                  "Do you want to save your changes?\n"),
          QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
                               
        if     ( ret == QMessageBox::Save )   saveCirc();
        else if( ret == QMessageBox::Cancel ) return false;
    }
    if(m_uxPhysicalWindow) m_uxPhysicalWindow->close();
    clear();
    if(m_uxGradeAct && Circuit::self())
    {
        QSignalBlocker blocker(m_uxGradeAct);
        m_uxGradeAct->setChecked(Circuit::self()->drawGrid());
    }

    Circuit::self()->setAutoBck( MainWindow::self()->autoBck() );

    m_curCirc = "";
    Simulator::self()->addToUpdateList( &m_outPane );

    MainWindow::self()->setFile( tr("New Circuit"));
    MainWindow::self()->settings()->setValue( "lastCircDir", m_lastCircDir );
    
    return true;
}

void CircuitWidget::openRecentFile()
{
    QAction* action = qobject_cast<QAction*>( sender() );
    if( !action ) return;

    QString file = action->data().toString();
    QFile pfile( file );
    if( pfile.exists() ) loadCirc( file );
    else{
        const QMessageBox::StandardButton ret
        = QMessageBox::warning( this, "CircuitWidget::openRecentFile",
                               tr("\nCan't find file:\n")+
                               file+"\n\n"+
                               tr("Do you want to remove it from Recent Circuits?\n"),
          QMessageBox::Yes | QMessageBox::No );

        if( ret != QMessageBox::Yes ) return;

        QSettings* settings = MainWindow::self()->settings();
        QStringList files = settings->value("recentCircList").toStringList();
        files.removeAll( file );
        settings->setValue("recentCircList", files );
        updateRecentFileActions();
    }
}

void CircuitWidget::openCirc()
{
    const QString dir = m_lastCircDir;
    QString fileName = QFileDialog::getOpenFileName( 0l, tr("Load Circuit"), dir,
                                        tr("Circuits (*.sim*);;All files (*.*)"));
    loadCirc( fileName );
}

void CircuitWidget::loadCirc( QString path )
{
    if( !path.isEmpty()
      &&(path.endsWith(".simu") || path.endsWith(".sim1")) )
    {
        if( !newCircuit() ) return;
        Circuit::self()->loadCircuit( path );
   
        m_curCirc = path;
        m_lastCircDir = path;
        MainWindow::self()->setFile(path.split("/").last());

        QSettings* settings = MainWindow::self()->settings();
        settings->setValue( "lastCircDir", m_lastCircDir );

        updateRecentFiles();

        m_infoWidget->setCircTime( 0 );
}   }

void CircuitWidget::saveCirc()
{
    if( m_curCirc.isEmpty() ) saveCircAs();
    else                      saveCirc( m_curCirc );
}

void CircuitWidget::saveCircAs()
{
    const QString dir = m_lastCircDir;
    QString fileName = QFileDialog::getSaveFileName( this, tr("Save Circuit"), dir,
                                                     tr("Circuits (*.sim1);;All files (*.*)") );
    if( fileName.isEmpty() ) return;

    saveCirc( fileName );
}

void CircuitWidget::saveCirc( QString file )
{
    if     (  file.endsWith(".simu") ) file = changeExt( file, ".sim1" );
    else if( !file.endsWith(".sim1") ) file.append(".sim1");

    if( Circuit::self()->saveCircuit( file ) )
    {
        m_curCirc = file;
        m_lastCircDir = file;
        MainWindow::self()->setFile( file.split("/").last() );
        MainWindow::self()->settings()->setValue( "lastCircDir", m_lastCircDir );
        updateRecentFiles();
    }
    else qDebug() << "\nError Saving Circuit:\n" << file;
}

void CircuitWidget::powerCirc()
{
    if( Simulator::self()->isPaused() )          powerCircOff();
    else if( powerCircAct->iconText() == "Off" ) powerCircOn();
    else if( powerCircAct->iconText() == "On" )  powerCircOff();
}

void CircuitWidget::powerCircOn()
{
    powerCircAct->setIcon( QIcon(":/poweron.png") );
    powerCircAct->setText(tr("Stop Simulation"));
    powerCircAct->setEnabled( true );
    powerCircAct->setIconText("On");
    pauseSimAct->setIcon( QIcon(":/pausesim.png") );
    pauseSimAct->setEnabled( true );
    MainWindow::self()->setState("▶");
    setMsg( " "+tr("Running")+" ", 0 );

    Simulator::self()->startSim();
}

void CircuitWidget::powerCircOff()
{
    if( Simulator::self()->isRunning() ) Simulator::self()->stopSim();

    powerCircAct->setIcon( QIcon(":/poweroff.png") );
    powerCircAct->setText(tr("Start Simulation"));
    powerCircAct->setIconText("Off");
    powerCircAct->setEnabled( true );
    pauseSimAct->setEnabled( false );
    pauseSimAct->setText(tr("Pause Simulation"));
    MainWindow::self()->setState("■");
    setMsg( " "+tr("Stopped")+" ", 1 );

    m_infoWidget->setRate( 0, 0 );
    Circuit::self()->update();
}

void CircuitWidget::powerCircDebug()
{
    if( Simulator::self()->isRunning() ) Simulator::self()->stopSim();

    powerCircAct->setIcon( QIcon(":/powerdeb.png") );
    powerCircAct->setIconText("Debug");
    powerCircAct->setEnabled( false );
    pauseSimAct->setEnabled( false );
    MainWindow::self()->setState("❚❚");
    setMsg( " "+tr("Debug")+"❚❚", 3 );

    m_infoWidget->setRate(-1 );  //m_rateLabel->setText( tr("Speed: Debugger") );

    Simulator::self()->startSim( true );
}

void CircuitWidget::pauseDebug()
{
    m_paused = false;
    Simulator::self()->pauseSim();
}

void CircuitWidget::debugPaused()
{
    if( m_paused ) return;
    m_paused = true;

    setMsg( " "+tr("Debug")+"❚❚", 3 );
    MainWindow::self()->setState("❚❚");
}

void CircuitWidget::resumeDebug()
{
    setMsg( " "+tr("Debug")+"  ▶ ", 4 );
    MainWindow::self()->setState("▶");
    Simulator::self()->resumeSim();
}

void CircuitWidget::pauseCirc()
{
    if( Simulator::self()->simState() > SIM_PAUSED )
    {
        Simulator::self()->pauseSim();
        setMsg( " "+tr("Paused")+" ", 1 );
        MainWindow::self()->setState("❚❚");
        pauseSimAct->setText(tr("Resume Simulation"));
        pauseSimAct->setIcon( QIcon(":/simpaused.png") );
        powerCircAct->setIcon( QIcon(":/poweroff.png") );
        powerCircAct->setIconText("Off");
    }
    else if( Simulator::self()->isPaused() )
    {
        Simulator::self()->resumeSim();
        setMsg( " "+tr("Running")+" ", 0 );
        MainWindow::self()->setState("▶");
        pauseSimAct->setText(tr("Pause Simulation"));
        pauseSimAct->setIcon( QIcon(":/pausesim.png") );
        powerCircAct->setIcon( QIcon(":/poweron.png") );
        powerCircAct->setIconText("On");
    }
}

void CircuitWidget::settApp()
{
    if( !m_appPropW )
    {
        m_appPropW = new AppDialog( this );
        QPoint p = mapToGlobal( QPoint(50, 50) );
        m_appPropW->move( p.x(), p.y() );
    }
    m_appPropW->show();
}

void CircuitWidget::openInfo()
{ QDesktopServices::openUrl(QUrl("http://simulide.com")); }

void CircuitWidget::about()
{
    if( !m_about ) m_about = new AboutDialog( this );
    m_about->show();
}

void CircuitWidget::setError( QString error )
{
    setMsg( error, 2 );
    m_infoWidget->setRate( -1 );
}

void CircuitWidget::setMsg( QString msg, int type )
{
    if     ( type == 0 ) m_msgLabel->setStyleSheet("QLabel { background-color: lightgreen; color: black;  font-weight: bold;}");
    else if( type == 1 ) m_msgLabel->setStyleSheet("QLabel { background-color: orange;     color: white;  font-weight: bold;}");
    else if( type == 2 ) m_msgLabel->setStyleSheet("QLabel { background-color: red;        color: yellow; font-weight: bold;}");
    else if( type == 3 ) m_msgLabel->setStyleSheet("QLabel { background-color: blue;       color: white;  font-weight: bold;}");
    else if( type == 4 ) m_msgLabel->setStyleSheet("QLabel { background-color: lightblue;  color: black;  font-weight: bold;}");
    m_msgLabel->setText( "   "+msg+"   " );
}

void CircuitWidget::updateRecentFiles()
{
    QSettings* settings = MainWindow::self()->settings();
    QStringList files = settings->value("recentCircList").toStringList();
    files.removeAll( m_curCirc );
    files.prepend( m_curCirc );
    while( files.size() > MaxRecentFiles ) files.removeLast();

    settings->setValue("recentCircList", files );
    updateRecentFileActions();
}

void CircuitWidget::updateRecentFileActions()
{
    QSettings* settings = MainWindow::self()->settings();
    QStringList files = settings->value("recentCircList").toStringList();

    int numRecentFiles = qMin( files.size(), (int)MaxRecentFiles );

    for( int i=0; i<numRecentFiles; i++ )
    {
        QString text = tr("&%1 %2").arg(i + 1).arg( getFileName( files[i] ) );
        recentFileActs[i]->setText(text);
        recentFileActs[i]->setData( files[i] );
        recentFileActs[i]->setVisible( true );
    }
    for( int i=numRecentFiles; i<MaxRecentFiles; i++ ) recentFileActs[i]->setVisible(false);
}

#include "moc_circuitwidget.cpp"
