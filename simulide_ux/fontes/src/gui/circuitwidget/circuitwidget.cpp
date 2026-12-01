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
#include <QGraphicsView>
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
#include <QKeySequence>
#include <QMap>
#include <QVector>

#include "circuitwidget.h"
#include "editorwindow.h"
#include "mainwindow.h"
#include "simulator.h"
#include "circuit.h"
#include "appdialog.h"
#include "filebrowser.h"
#include "infowidget.h"
#include "about.h"
#include "utils.h"

// SimulIDE UX V3 - controle de grade + mapa de ligacoes.
// O mapa apresenta conectividade real; nao presume encapsulamentos fisicos.
namespace {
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
};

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
        r.origin = r.fromBlock + QStringLiteral(" / ") + r.fromPin;
        r.destination = r.toBlock + QStringLiteral(" / ") + r.toPin;
        records.append( r );
    }
    return records;
}

void uxRenderWiring( QTableWidget* table, QGraphicsScene* canvas, QLabel* summary )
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
} // namespace SimulIDE UX V3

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

    m_uxPhysicalAct = new QAction(uxWiringIcon(), tr("Vista Física"), this);
    m_uxPhysicalAct->setObjectName(QStringLiteral("SIMULIDE_UX_VistaFisica"));
    m_uxPhysicalAct->setToolTip(tr("Vista Física: mapa lógico de terminais e ligações"));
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
    dialog->setWindowTitle(tr("SimulIDE UX - Vista Física (mapa de ligações)"));
    dialog->resize(1020, 690);
    dialog->setMinimumSize(750, 520);

    QVBoxLayout* layout = new QVBoxLayout(dialog);
    QLabel* header = new QLabel(tr("Vista Física · Etapa 1: mapa topológico das conexões do circuito"),dialog);
    QFont font = header->font(); font.setPointSize(font.pointSize()+2); font.setBold(true);
    header->setFont(font);
    layout->addWidget(header);
    QLabel* warning = new QLabel(tr("Blocos ilustrativos: não representam encapsulamentos, posições ou números físicos de pinos. "
                                  "Os nomes dos terminais são extraídos do SimulIDE."),dialog);
    warning->setWordWrap(true);
    layout->addWidget(warning);
    QLabel* summary = new QLabel(dialog);
    layout->addWidget(summary);

    QHBoxLayout* commands = new QHBoxLayout();
    QPushButton* refresh = new QPushButton(tr("Atualizar ligações"),dialog);
    QPushButton* copy = new QPushButton(tr("Copiar tabela"),dialog);
    commands->addWidget(refresh);
    commands->addWidget(copy);
    commands->addStretch();
    layout->addLayout(commands);

    QSplitter* split = new QSplitter(Qt::Vertical,dialog);
    QGraphicsScene* scene = new QGraphicsScene(split);
    QGraphicsView* view = new QGraphicsView(scene,split);
    view->setRenderHint(QPainter::Antialiasing,true);
    view->setDragMode(QGraphicsView::ScrollHandDrag);
    split->addWidget(view);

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
    split->setSizes(QList<int>() << 370 << 230);
    layout->addWidget(split,1);

    QLabel* bottom = new QLabel(tr("As junções são mostradas como nós. A vista realista de bancada "
                                  "dependerá de encapsulamentos verificados em uma etapa futura."),dialog);
    bottom->setWordWrap(true);
    layout->addWidget(bottom);

    auto render = [table,scene,summary]() {
        uxRenderWiring(table,scene,summary);
    };
    connect(refresh,&QPushButton::clicked,dialog,render);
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
