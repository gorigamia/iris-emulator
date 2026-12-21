#include "QtPreferences.h"
#include "core/audio/AudioOutput.h"
#include "CoverView.h"
#include "FrameClock.h"
#include <QOpenGLWidget>
#include "core/EmulatorCore.h"
#include "core/lynx/LynxSystem.h"
#include "core/jaguar/JaguarSystem.h"
#include "core/AppSettings.h"
#include <memory>

namespace {
const QStringList extensions = {"*.jag","*.j64","*.abs","*.cof","*.lnx","*.lyx","*.a26","*.bin","*.rom","*.cue"};
const QStringList consoles = {"Jaguar","Lynx","Atari 2600","Jaguar CD"};
enum System { Jaguar, Lynx, VCS, CD };

System detect(const QFileInfo &file, bool inspect=false) {
    auto ext=file.suffix().toLower();
    if(ext=="cue") return CD;
    if(ext=="lnx" || ext=="lyx") return Lynx;
    if(ext=="bin" || ext=="rom"){
        if(inspect){
            QFile rom(file.filePath());
            if(rom.open(QFile::ReadOnly) && rom.read(4)=="LYNX") return Lynx;
        }
        if(file.size()>=0x100000-8192 || file.absoluteFilePath().contains("/jaguar/",Qt::CaseInsensitive)) return Jaguar;
        return VCS;
    }
    return ext=="a26"?VCS:Jaguar;
}

class Display : public QWidget {
    class Surface final : public QOpenGLWidget {
        Display &display;
    public:
        explicit Surface(Display &owner) : QOpenGLWidget(&owner), display(owner) {
            setAttribute(Qt::WA_TransparentForMouseEvents);
        }
        void paintGL() override { display.draw(this); }
    };
    Surface *surface=nullptr;
public:
    QImage frame;
    QString rate;
    int aspect=0;
    bool smooth=false, lines=false, stats=false, paused=false;
    System console=Jaguar;
    explicit Display(bool useGL){
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_OpaquePaintEvent);
        if(useGL){
            QOpenGLContext probe;
            if(probe.create()){
                auto layout=new QVBoxLayout(this);
                layout->setContentsMargins(0,0,0,0);
                surface=new Surface(*this);
                layout->addWidget(surface);
            }
        }
    }
    void present(){
        if(surface) surface->update();
        else update();
    }
    void paintEvent(QPaintEvent*) override {
        if(!surface) draw(this);
    }
    void draw(QPaintDevice *device){
        QPainter p(device);
        p.fillRect(rect(),Qt::black);
        if(frame.isNull()) return;
        auto size=frame.size();
        if(!aspect && console!=Lynx) size=QSize(4,3);
        if(aspect==2) size=this->size();
        else if(aspect==3 && width()>=size.width() && height()>=size.height())
            size*=qMin(width()/size.width(),height()/size.height());
        else size.scale(this->size(),Qt::KeepAspectRatio);
        QRect target(QPoint(),size);
        target.moveCenter(rect().center());
        p.setRenderHint(QPainter::SmoothPixmapTransform,smooth);
        p.drawImage(target,frame);
        if(lines && size.height()>=2*frame.height()){
            p.setPen(QColor(0,0,0,62));
            for(int y=0;y<frame.height();++y){
                int row=target.top()+y*size.height()/frame.height();
                p.drawLine(target.left(),row,target.right(),row);
            }
        }
        if(paused || (stats && !rate.isEmpty())){
            p.fillRect(width()-139,14,125,34,QColor(13,17,30,210));
            p.setPen(Qt::white);
            p.drawText(QRect(width()-139,14,125,34),Qt::AlignCenter,paused?"Pausado":rate);
        }
    }
};

class Iris : public QMainWindow {
    QSettings cfg;
    SDLInput input;
    std::unique_ptr<IEmulatorCore> core;
    QStackedWidget *pages=new QStackedWidget;
    Display *screen=new Display(cfg.value("renderer",0).toInt()==0 &&
                                 !qEnvironmentVariableIsSet("IRIS_SOFTWARE_VIDEO"));
    QTreeWidget *games=new QTreeWidget;
    QListWidget *nav=new QListWidget;
    QLineEdit *search=new QLineEdit;
    QLabel *count=new QLabel;
    QTabBar *systems=new QTabBar;
    CoverView *covers=new CoverView;
    QStackedWidget *views=new QStackedWidget;
    QLabel *hint=new QLabel;
    QDockWidget *debugger=nullptr;
    QLabel *values=new QLabel;
    QLabel *soundStatus=new QLabel;
    quint64 frames=0;
    unsigned lastPeak=0,maxPeak=0;
    void theme(int index){
        QString accent=QStringList{"#ff5356","#ffb634","#f6975b","#6bcaff","#a99afa"}.value(index,"#a99afa");
        QString surface=QStringList{"#271619","#25201a","#2b1e18","#142337","#191b2c"}.value(index,"#191b2c");
        setStyleSheet(QString(R"(
            QFrame#rail,QMenuBar,QStatusBar,QDockWidget::title {background:%2;}
            #primary {background:%1;color:#110f17;font-weight:600;border:none;padding:10px 18px;}
            #primary:hover{background:#f7f4fa;}
            QTabBar::tab {padding:11px 15px;border-bottom:3px solid transparent;background:transparent;color:#afb6c8;}
            QTabBar::tab:selected{color:%1;border-bottom-color:%1;font-weight:600;}
            QTabBar::tab:hover {background:#262c3d;}
            QListWidget::item:selected,QTreeWidget::item:selected{background:%2;color:%1;}
            QHeaderView::section{background:%2;}
            QLabel#title{color:%1;}
            QMenuBar::item{padding:6px 11px;}
            QPushButton:checked {color:%1;border:1px solid %1;}
        )").arg(accent,surface));
    }
    void toggleCovers(bool enabled){
        cfg.setValue("covers",enabled);
        views->setCurrentIndex(enabled?1:0);
        hint->setText(enabled?"Botão direito para escolher ou baixar uma capa":"Duplo clique para jogar   •   Arraste uma ROM ou pasta");
        if(enabled) covers->rebuild(games);
    }
    void updateDebug(){
        if(!core)return;
        QString audio=screen->paused?"Pausado":mute->isChecked()?"Sem som • Ctrl+M":
            cfg.value("volume",80).toInt()==0?"Volume em zero":IrisAudio::live()?"Som ativo":"Saída indisponível";
        soundStatus->setText(audio+"    ");
        if(!debugger->isVisible()) return;
        QString registers;
        if(screen->console==Jaguar || screen->console==CD) registers=QString("PC 68000   $%1").arg(static_cast<JaguarSystem*>(core.get())->programCounter(),8,16,QChar('0'));
        if(screen->console==VCS) registers=QString("PC 6507    $%1").arg(static_cast<EmulatorCore*>(core.get())->programCounter(),4,16,QChar('0'));
        if(screen->console==Lynx){
            auto r=static_cast<LynxSystem*>(core.get())->getDebugInfo();
            registers=QString("PC 65C02   $%1\nA %2   X %3   Y %4\nCiclos     %5").arg(r.pc,4,16,QChar('0')).arg(r.a,2,16,QChar('0')).arg(r.x,2,16,QChar('0')).arg(r.y,2,16,QChar('0')).arg(r.totalCycles);
        }
        values->setText(QString("%1\n%2 × %3    %4\nQuadros    %5\n\n%6\n\n%7\nDriver     %8\nPico PCM   %9 / 32768\nAmostras   %10\n%11")
            .arg(consoles[screen->console]).arg(core->getFrameWidth()).arg(core->getFrameHeight()).arg(screen->rate).arg(frames)
            .arg(registers).arg(audio).arg(QString::fromUtf8(SDL_GetCurrentAudioDriver())).arg(lastPeak).arg(IrisAudio::count.load()).arg(QString::fromStdString(IrisAudio::error)));
    }
    void debugPanel(){
        debugger=new QDockWidget("Depuração",this);
        debugger->setFeatures(QDockWidget::DockWidgetClosable);
        auto panel=new QWidget;
        auto box=new QVBoxLayout(panel);
        values->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        values->setTextInteractionFlags(Qt::TextSelectableByMouse);
        values->setMinimumSize(206,250);
        values->setAlignment(Qt::AlignLeft|Qt::AlignTop);
        values->setWordWrap(true);
        box->addWidget(values);
        auto halt=new QPushButton("Pausar / continuar");
        auto step=new QPushButton("Avançar um quadro");
        box->addWidget(halt);box->addWidget(step);box->addStretch();
        connect(halt,&QPushButton::clicked,pause,&QAction::trigger);
        connect(step,&QPushButton::clicked,this,[this]{
            if(!core)return;
            manual=true;syncPause();
            screen->paused=false;
            clock.reset(now());
            advance();
            screen->paused=true;
            updateDebug();
        });
        debugger->setWidget(panel);
        addDockWidget(Qt::RightDockWidgetArea,debugger);
        debugger->hide();
        auto toggle=debugger->toggleViewAction();
        toggle->setShortcut(QKeySequence("Ctrl+D"));
        menuBar()->addAction(toggle);
        addAction(toggle);
        connect(debugger,&QDockWidget::visibilityChanged,this,[this]{updateDebug();});
        statusBar()->addPermanentWidget(soundStatus);
    }
    void welcome(bool preview=false){
        QDialog intro(this);
        intro.setWindowTitle("Boas-vindas ao Íris");
        intro.setFixedWidth(640);
        auto box=new QVBoxLayout(&intro);
        box->setContentsMargins(34,30,34,30);
        box->setSpacing(16);
        auto logo=new QLabel;
        logo->setPixmap(windowIcon().pixmap(68,68));
        box->addWidget(logo);
        auto title=new QLabel("Boas-vindas ao Íris");
        title->setObjectName("title");box->addWidget(title);
        auto note=new QLabel("Sua coleção Atari em um só lugar. Escolha as pastas dos jogos, confira os botões do controle e teste o som antes de começar.");
        note->setWordWrap(true);box->addWidget(note);
        auto cards=new QHBoxLayout;
        for(int i=0;i<4;++i){
            auto card=new QLabel(consoles[i]);
            card->setAlignment(Qt::AlignCenter);
            card->setStyleSheet("padding:12px 4px;border-radius:5px;font-weight:600;background:#24293b;color:"+QStringList{"#ff7272","#ffc459","#f99c66","#7bc6ff"}[i]);
            cards->addWidget(card);
        }
        box->addLayout(cards);
        auto total=new QLabel;
        auto refresh=[&]{total->setText(QString("%1 jogos encontrados em %2 pastas").arg(games->topLevelItemCount()).arg(cfg.value("folders").toStringList().size()));};
        refresh();box->addWidget(total);
        auto row=new QHBoxLayout;
        for(auto entry:{qMakePair("Pastas",4),qMakePair("Controles",3),qMakePair("Áudio",1),qMakePair("BIOS e região",2)}){
            auto action=new QPushButton(entry.first);
            connect(action,&QPushButton::clicked,&intro,[&,entry]{
                Preferences settings(cfg,input,&intro);
                settings.pageIndex(entry.second);
                if(settings.exec()){populate();apply();refresh();}
            });
            row->addWidget(action);
        }
        box->addLayout(row);
        auto go=new QPushButton("Entrar na biblioteca");
        go->setObjectName("primary");
        connect(go,&QPushButton::clicked,&intro,&QDialog::accept);
        box->addWidget(go);
        if(preview){
            intro.setAttribute(Qt::WA_DontShowOnScreen);
            intro.show();
            intro.grab().save(dataDir+"/welcome.png");
        }else if(intro.exec())cfg.setValue("welcomed",true);
    }
    QAction *pause,*stop,*reset,*full,*capture,*mute,*save,*restore;
    QTimer timer,controllers;
    QElapsedTimer elapsed;
    FrameClock clock;
    int ticks=0;
    qint64 measured=0,retryAt=0;
    QString path;
    bool manual=false, away=false, modal=false, testing;
    QStringList recent,favorites;
    QString dataDir;
    double now() const {return elapsed.nsecsElapsed()/1e9;}
    void syncPause(){
        screen->paused=manual || modal || (away && cfg.value("background",true).toBool());
        pause->setText(manual?"Continuar":"Pausar");
        input.clearAllKeyStates();
        if(core){
            core->setAudioEnabled(!screen->paused && !mute->isChecked());
            if(screen->paused) timer.stop();
            else {
                clock.reset(now());
                ticks=0;
                measured=elapsed.elapsed();
                timer.start();
            }
        }
        updateDebug();
        screen->present();
    }
    void apply(){
        screen->aspect=cfg.value("aspect",0).toInt();
        screen->smooth=cfg.value("filter").toInt();
        screen->lines=cfg.value("lines").toBool();
        screen->stats=cfg.value("stats").toBool();
        mute->setChecked(cfg.value("mute",false).toBool());
        if(core) core->setAudioVolume(cfg.value("volume",80).toInt());
        syncPause();
    }
    void advance(){
        if(!core || screen->paused) return;
        const int n=clock.advance(now(),[this]{
            switch(screen->console){
            case CD:
            case Jaguar: static_cast<JaguarSystem*>(core.get())->setJaguarInputState(input.pollJaguar()); break;
            case Lynx: static_cast<LynxSystem*>(core.get())->setLynxInputState(input.pollLynx()); break;
            case VCS: core->setJoystickState(input.poll()); break;
            }
            core->step();
            return core->frameSeconds();
        });
        if(!n) return;
        ticks+=n;
        frames+=n;
        auto delta=elapsed.elapsed()-measured;
        if(delta>=1000){
            screen->rate=QString::number(ticks*1000./delta,'f',1)+" Hz";
            if(!mute->isChecked() && !IrisAudio::live() && retryAt<measured){
                retryAt=measured+5000;
                core->initAudio(cfg.value("device").toString().toStdString());
                core->setAudioEnabled(true);
            }
            lastPeak=IrisAudio::peak.exchange(0);
            maxPeak=qMax(lastPeak,maxPeak);
            updateDebug();
            measured+=delta;
            ticks=0;
            auto message=consoles[screen->console]+"    •    "+screen->rate+"    •    "+QFileInfo(path).fileName();
            if(screen->console==Jaguar && static_cast<JaguarSystem*>(core.get())->cartridgeCRC()==0x6f8b2547)
                message+="    •    C inicia   /   B confirma a pista   /   A volta";
            statusBar()->showMessage(message);
        }
        auto pixels=core->getFrameBuffer();
        int w=core->getFrameWidth(), h=core->getFrameHeight();
        if(pixels && w>0 && h>0 && w<=core->frameStride()){
            auto format=(screen->console==VCS)?QImage::Format_RGB32:QImage::Format_RGBX8888;
            screen->frame=QImage(reinterpret_cast<const uchar*>(pixels),w,h,core->frameStride()*4,format).copy();
            screen->present();
        }
    }
    void setFull(bool on){
        if(on)debugger->hide();
        menuBar()->setVisible(!on);
        statusBar()->setVisible(!on);
        if(on) showFullScreen();
        else if(isFullScreen()) showNormal();
    }
    void actions(){
        for(auto a:{pause,stop,reset,full,capture}) a->setEnabled(bool(core));
        save->setEnabled(core && screen->console==Lynx);
        restore->setEnabled(save->isEnabled() && QFileInfo::exists(stateFile()));
        debugger->toggleViewAction()->setEnabled(bool(core));
        if(!core){debugger->hide();soundStatus->clear();}
    }
    void finish(){
        timer.stop();
        screen->frame={};
        screen->rate.clear();
        if(core){ core->stop(); core->closeAudio(); core.reset(); }
        manual=false;
        input.clearAllKeyStates();
    }
    void home(){
        finish();
        setFull(false);
        pages->setCurrentIndex(0);
        theme(systems->currentIndex()-1);
        setWindowTitle("Íris Emulator");
        statusBar()->clearMessage();
        actions();
        if(!testing) populate();
        views->currentWidget()->setFocus();
    }
    QString stateFile() const {
        auto hash=QCryptographicHash::hash(path.toUtf8(),QCryptographicHash::Sha256).toHex();
        return dataDir+"/"+QString::fromLatin1(hash)+".state";
    }
    void state(bool write){
        bool ok=write?core->saveState(stateFile().toStdString()):core->loadState(stateFile().toStdString());
        actions();
        if(!ok) QMessageBox::warning(this,"Lynx","Falha ao acessar o estado do jogo.");
        else statusBar()->showMessage(write?"Estado salvo":"Estado carregado",2500);
    }
    void prefs(){
        modal=true;
        syncPause();
        auto device=cfg.value("device").toString();
        auto folders=cfg.value("folders");
        Preferences dialog(cfg,input,this);
        int platform=core?int(screen->console):systems->currentIndex()-1;
        dialog.controllerIndex(platform==VCS?2:platform==Lynx?1:0);
        if(dialog.exec() && !core && folders!=cfg.value("folders")) populate();
        if(core && device!=cfg.value("device").toString()) core->initAudio(cfg.value("device").toString().toStdString());
        modal=false;
        apply();
        if(core) screen->setFocus();
    }
    void open(){
        modal=true;
        syncPause();
        auto file=QFileDialog::getOpenFileName(this,"Abrir jogo",cfg.value("lastDir").toString(),
                                               "Jogos Atari ("+extensions.join(' ')+")");
        modal=false;
        syncPause();
        if(!file.isEmpty()) play(file);
    }
    void addFolder(QString dir={}){
        if(dir.isEmpty()) dir=QFileDialog::getExistingDirectory(this,"Adicionar pasta de jogos");
        if(dir.isEmpty()) return;
        auto folders=cfg.value("folders").toStringList();
        if(!folders.contains(dir)) cfg.setValue("folders",folders<<dir);
        search->clear();
        nav->setCurrentRow(0);
        populate();
    }
    void filter(){
        int selected=nav->currentRow(), visible=0;
        auto term=search->text().trimmed();
        int system=systems->currentIndex()-1;
        for(int i=0;i<games->topLevelItemCount();++i){
            auto item=games->topLevelItem(i);
            auto p=item->data(1,Qt::UserRole).toString();
            bool show=selected<=0 || (selected==1 && favorites.contains(p)) ||
                (selected==2 && recent.contains(p));
            show=show && (system<0 || item->text(2)==consoles[system]) && (item->text(1).contains(term,Qt::CaseInsensitive) || QFileInfo(p).fileName().contains(term,Qt::CaseInsensitive));
            item->setHidden(!show);
            if(show) ++visible;
        }
        if(views->currentIndex()==1) covers->rebuild(games);
        count->setText(visible?QString("%1 jogos").arg(visible):"Nenhum jogo encontrado");
        if(games->currentItem() && games->currentItem()->isHidden()) games->setCurrentItem(nullptr);
    }
    void favorite(QTreeWidgetItem *item){
        if(!item) return;
        auto file=item->data(1,Qt::UserRole).toString();
        if(!favorites.removeAll(file)) favorites<<file;
        cfg.setValue("favorites",favorites);
        item->setText(0,favorites.contains(file)?"★":"☆");
        filter();
    }
    void populate(){
        games->setUpdatesEnabled(false);
        games->setSortingEnabled(false);
        games->clear();
        QSet<QString> seen,tracks;
        for(auto dir:cfg.value("folders").toStringList()){
            QDirIterator it(dir,{"*.cue"},QDir::Files,QDirIterator::Subdirectories);
            while(it.hasNext()){
                QFile cue(it.next());
                if(cue.size()>1024*1024 || !cue.open(QFile::ReadOnly)) continue;
                QRegularExpression rx(R"cue(^\s*FILE\s+(?:"([^"]+)"|(\S+)))cue",QRegularExpression::CaseInsensitiveOption);
                while(!cue.atEnd()){
                    auto m=rx.match(QString::fromUtf8(cue.readLine()));
                    if(m.hasMatch())tracks.insert(QDir::cleanPath(it.fileInfo().dir().absoluteFilePath(m.captured(1)+m.captured(2))).toCaseFolded());
                }
            }
        }
        auto append=[&](const QFileInfo &f){
            auto p=f.absoluteFilePath();
            if(tracks.contains(p.toCaseFolded()) || seen.contains(p) || !f.isFile() || (f.size()<=512 && detect(f)!=CD && detect(f)!=Jaguar)) return;
            seen.insert(p);
            auto system=detect(f);
            auto item=new QTreeWidgetItem(games,{favorites.contains(p)?"★":"☆",f.completeBaseName(),
                consoles[system],f.suffix().toUpper()});
            item->setData(1,Qt::UserRole,p);
            item->setToolTip(1,QDir::toNativeSeparators(p));
            item->setToolTip(0,"Alternar favorito");
            item->setTextAlignment(0,Qt::AlignCenter);
            item->setForeground(0,QColor("#ffca72"));
            item->setForeground(2,QColor(QStringList{"#73d9cb","#ffb57b","#b6a4ff","#88bfff"}[system]));
        };
        for(auto file:recent) append(QFileInfo(file));
        for(auto file:favorites) append(QFileInfo(file));
        for(auto dir:cfg.value("folders").toStringList()){
            QDirIterator it(dir,extensions,QDir::Files,QDirIterator::Subdirectories);
            while(it.hasNext()) append(it.nextFileInfo());
        }
        games->setSortingEnabled(nav->currentRow()!=2);
        filter();
        games->setUpdatesEnabled(true);
        covers->identify(games,[this]{filter();});
    }
    void library(){
        auto page=new QWidget;
        auto body=new QHBoxLayout(page);
        body->setContentsMargins(0,0,0,0);
        body->setSpacing(0);
        auto rail=new QFrame;
        rail->setObjectName("rail");
        rail->setFixedWidth(176);
        auto left=new QVBoxLayout(rail);
        left->setContentsMargins(14,26,14,20);
        left->setSpacing(12);
        auto brand=new QLabel;
        brand->setPixmap(windowIcon().pixmap(54,54));
        auto heading=new QHBoxLayout;
        heading->addWidget(brand);
        heading->addWidget(new QLabel("<b style='font-size:22pt'>Íris</b>"));
        heading->addStretch();
        left->addLayout(heading);
        left->addSpacing(18);
        left->addWidget(new QLabel("   COLEÇÃO"));
        nav->addItems({"Todos os jogos","Favoritos","Recentes"});
        nav->setCurrentRow(0);
        left->addWidget(nav,1);
        auto settings=new QPushButton("Configurações");
        connect(settings,&QPushButton::clicked,this,&Iris::prefs);
        left->addWidget(settings);
        body->addWidget(rail);
        auto right=new QVBoxLayout;
        right->setContentsMargins(26,26,26,12);
        right->setSpacing(16);
        auto top=new QHBoxLayout;
        auto title=new QLabel("Biblioteca");
        title->setObjectName("title");
        top->addWidget(title);
        top->addStretch();
        auto folder=new QPushButton("+  Adicionar pasta");
        auto file=new QPushButton("Abrir jogo");
        file->setObjectName("primary");
        connect(folder,&QPushButton::clicked,this,[this]{addFolder();});
        connect(file,&QPushButton::clicked,this,&Iris::open);
        top->addWidget(folder);
        top->addWidget(file);
        right->addLayout(top);
        search->setPlaceholderText("Buscar por título");
        search->setClearButtonEnabled(true);
        systems->addTab("Todos");
        for(auto console:consoles)systems->addTab(console);
        systems->setDrawBase(false);
        systems->setCurrentIndex(qBound(0,cfg.value("tab",0).toInt(),4));
        connect(systems,&QTabBar::currentChanged,this,[this](int i){
            cfg.setValue("tab",i);theme(i-1);filter();
        });
        right->addWidget(systems);
        auto tools=new QHBoxLayout;
        tools->addWidget(search);
        auto mode=new QPushButton("Capas");
        mode->setCheckable(true);
        mode->setChecked(cfg.value("covers",false).toBool());
        mode->setToolTip("Alternar entre lista e galeria de capas");
        connect(mode,&QPushButton::toggled,this,&Iris::toggleCovers);
        tools->addWidget(mode);
        right->addLayout(tools);
        games->setHeaderLabels({"","Jogo","Console","Formato"});
        games->setRootIsDecorated(false);
        auto enter=new QShortcut(QKeySequence(Qt::Key_Return),games);
        enter->setContext(Qt::WidgetShortcut);
        connect(enter,&QShortcut::activated,this,[this]{
            if(auto item=games->currentItem()) play(item->data(1,Qt::UserRole).toString());
        });
        games->setUniformRowHeights(true);
        games->setAlternatingRowColors(true);
        games->setEditTriggers(QAbstractItemView::NoEditTriggers);
        games->header()->setStretchLastSection(false);
        games->header()->setSectionResizeMode(1,QHeaderView::Stretch);
        games->setColumnWidth(0,44);
        games->setColumnWidth(2,122);
        games->setColumnWidth(3,100);
        games->sortByColumn(1,Qt::AscendingOrder);
        views->addWidget(games);
        views->addWidget(covers);
        covers->setDirectory(dataDir+"/covers");
        covers->favorite=[this](QString path){
            for(int i=0;i<games->topLevelItemCount();++i){
                auto item=games->topLevelItem(i);
                if(item->data(1,Qt::UserRole)==path){favorite(item);break;}
            }
        };
        connect(covers,&QListWidget::itemActivated,this,[this](auto item){play(item->data(Qt::UserRole).toString());});
        right->addWidget(views,1);
        toggleCovers(mode->isChecked());
        auto foot=new QHBoxLayout;
        count->setMinimumWidth(172);
        foot->addWidget(count);
        foot->addStretch();
        foot->addWidget(hint);
        right->addLayout(foot);
        body->addLayout(right,1);
        pages->addWidget(page);
        pages->addWidget(screen);
        setCentralWidget(pages);
        connect(nav,&QListWidget::currentRowChanged,this,[this](int row){
            if(row==2 || !games->isSortingEnabled()) populate();
            else filter();
        });
        connect(search,&QLineEdit::textChanged,this,&Iris::filter);
        connect(games,&QTreeWidget::itemClicked,this,[this](auto item,int col){if(!col) favorite(item);});
        connect(games,&QTreeWidget::itemActivated,this,[this](auto item,int col){
            if(col) play(item->data(1,Qt::UserRole).toString());
        });
    }
    void menus(){
        auto file=menuBar()->addMenu("&Arquivo");
        file->addAction("Abrir jogo…",QKeySequence("Ctrl+O"),this,&Iris::open);
        file->addAction("Configurações…",QKeySequence("Ctrl+,"),this,&Iris::prefs);
        file->addSeparator();
        file->addAction("Sair",QKeySequence::Quit,this,&QWidget::close);
        auto emu=menuBar()->addMenu("&Emulação");
        pause=emu->addAction("Pausar",QKeySequence("F7"),this,[this]{manual=!manual;syncPause();});
        reset=emu->addAction("Reiniciar",QKeySequence("F8"),this,[this]{play(path);});
        stop=emu->addAction("Voltar à biblioteca",QKeySequence("F6"),this,&Iris::home);
        emu->addSeparator();
        save=emu->addAction("Salvar estado do Lynx",QKeySequence("F5"),this,[this]{state(true);});
        restore=emu->addAction("Carregar estado do Lynx",QKeySequence("F9"),this,[this]{state(false);});
        auto view=menuBar()->addMenu("&Exibir");
        auto fetch=view->addAction("Buscar capas visíveis no Libretro");
        fetch->setCheckable(true);
        fetch->setChecked(cfg.value("fetch",false).toBool());
        covers->setAutomatic(fetch->isChecked());
        connect(fetch,&QAction::toggled,this,[this](bool on){
            cfg.setValue("fetch",on);covers->setAutomatic(on);
        });
        full=view->addAction("Tela cheia",QKeySequence("F11"),this,[this]{setFull(!isFullScreen());});
        capture=view->addAction("Capturar imagem",QKeySequence("F12"),this,[this]{
            auto dir=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)+"/Iris";
            auto out=dir+"/"+QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss-zzz")+".png";
            if(QDir().mkpath(dir) && screen->frame.save(out)) statusBar()->showMessage(out,3000);
            else QMessageBox::warning(this,"Captura","Não foi possível salvar a imagem.");
        });
        mute=view->addAction("Silenciar");
        mute->setCheckable(true);
        mute->setShortcut(QKeySequence("Ctrl+M"));
        connect(mute,&QAction::toggled,this,[this](bool enabled){cfg.setValue("mute",enabled);syncPause();});
        debugPanel();
        auto help=menuBar()->addMenu("Ajuda");
        auto intro=help->addAction("Boas-vindas",this,[this]{welcome();});
        connect(help,&QMenu::aboutToShow,this,[this,intro]{intro->setEnabled(!core);});
        for(auto menu:{file,emu,view}) addActions(menu->actions());
        actions();
    }
    bool eventFilter(QObject *obj,QEvent *event) override {
        if(core && !modal && QApplication::activeWindow()==this &&
           (event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease)){
            auto e=static_cast<QKeyEvent*>(event);
            if(e->modifiers().testFlag(Qt::KeypadModifier) && e->key()>=Qt::Key_0 && e->key()<=Qt::Key_9 && screen->console==VCS){
                input.setKeypadDigit(e->key()-Qt::Key_0,event->type()==QEvent::KeyPress);
                return true;
            }
            if(e->key()==Qt::Key_Escape && event->type()==QEvent::KeyPress){
                if(isFullScreen()) setFull(false);
                else {manual=!manual;syncPause();}
                return true;
            }
            if((e->key()<Qt::Key_F5 || e->key()>Qt::Key_F12) && !e->modifiers().testFlag(Qt::ControlModifier) && !e->modifiers().testFlag(Qt::AltModifier)){
                if(!e->isAutoRepeat()) input.setQtKeyState(e->key(),event->type()==QEvent::KeyPress);
                return true;
            }
        }
        return QMainWindow::eventFilter(obj,event);
    }
    void dragEnterEvent(QDragEnterEvent *e) override {
        if(e->mimeData()->hasUrls() && e->mimeData()->urls().first().isLocalFile()) e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e) override {
        auto p=e->mimeData()->urls().first().toLocalFile();
        if(QFileInfo(p).isDir()){ if(!core) addFolder(p); }
        else play(p);
    }
public:
    Iris(QString dir,bool test):cfg(dir+"/iris.ini",QSettings::IniFormat),testing(test),dataDir(dir){
        QDir().mkpath(dir);
        setWindowIcon(QIcon(":/iris_logo_512.png"));
        setAcceptDrops(true);
        setMinimumSize(780,510);
        resize(1080,700);
        restoreGeometry(cfg.value("geometry").toByteArray());
        if(!cfg.contains("folders")){
            QFile defaults(QCoreApplication::applicationDirPath()+"/data/library.txt");
            QStringList dirs;
            if(defaults.open(QFile::ReadOnly)){
                while(!defaults.atEnd()){
                    auto dir=QString::fromUtf8(defaults.readLine()).trimmed();
                    if(!dir.isEmpty() && QDir(dir).exists()) dirs<<dir;
                }
                cfg.setValue("folders",dirs);
            }
        }
        recent=cfg.value("recent").toStringList();
        favorites=cfg.value("favorites").toStringList();
        for(int i=0;i<int(InputAction::Count);++i){
            auto key=InputBinding::fromSettingsString(cfg.value("keys/"+QString::number(i)).toString());
            if(key.isValid()) input.setBinding(InputAction(i),key);
            QString padKey="pad/"+QString::number(i);
            if(cfg.contains(padKey)) input.padBindings[i]=InputBinding::fromSettingsString(cfg.value(padKey).toString());
        }
        elapsed.start();
        timer.setTimerType(Qt::PreciseTimer);
        timer.setInterval(2);
        connect(&timer,&QTimer::timeout,this,&Iris::advance);
        connect(&controllers,&QTimer::timeout,this,[this]{input.refreshController();});
        controllers.start(800);
        library();
        menus();
        apply();
        home();
        qApp->installEventFilter(this);
        connect(qApp,&QApplication::applicationStateChanged,this,[this](Qt::ApplicationState state){
            away=!testing && state!=Qt::ApplicationActive;
            syncPause();
        });
    }
    ~Iris(){
        qApp->removeEventFilter(this);
        if(!isFullScreen()) cfg.setValue("geometry",saveGeometry());
        finish();
    }
    bool play(QString file){
        QFileInfo f(file);
        if(!f.isFile() || (f.size()<=512 && detect(f)!=CD && detect(f)!=Jaguar) || !extensions.contains("*."+f.suffix().toLower())){
            if(!testing) QMessageBox::warning(this,"Abrir jogo","Arquivo ausente ou formato de ROM incompatível.");
            return false;
        }
        finish();
        path=f.absoluteFilePath();
        screen->console=detect(f,true);
        theme(screen->console);
        frames=0;lastPeak=maxPeak=0;retryAt=0;
        auto &opts=AppSettings::instance();
        opts.setString("Lynx/BiosPath",cfg.value("bios").toString().toStdString());
        const int boot=cfg.value("jagBoot",0).toInt();
        opts.setBool("Jaguar/UseBIOS",boot!=3 && screen->console==Jaguar);
        opts.setBool("Jaguar/KSeries",boot==1);
        opts.setString("Jaguar/BIOSFile",boot==2?cfg.value("jagBios").toString().toStdString():"");
        constexpr int rates[]={100,125,150,200};
        opts.setInt("Jaguar/Performance",rates[qBound(0,cfg.value("jagSpeed").toInt(),3)]);
        opts.setString("Jaguar/TVStandard",cfg.value("region").toInt()?"PAL":"NTSC");
        opts.setString("Jaguar/EEPROMPath",(dataDir+"/eeproms").toStdString());
        int mode=cfg.value("blitter").toInt();
        if(mode) opts.setBool("Jaguar/FastBlitter",mode==2);
        else opts.remove("Jaguar/FastBlitter");
        switch(screen->console){
        case CD:
        case Jaguar: core=std::make_unique<JaguarSystem>(); break;
        case Lynx: core=std::make_unique<LynxSystem>(); break;
        case VCS: core=std::make_unique<EmulatorCore>(); break;
        }
        bool loaded=false;
        try {loaded=core->loadROM(path.toLocal8Bit().toStdString());}
        catch(const std::exception &){loaded=false;}
        if(!loaded){
            auto reason=screen->console==CD?QString("Use um CUE com faixas BIN de 2352 bytes na mesma pasta e cabeçalho de inicialização Jaguar CD."):QString("Verifique a ROM e a BIOS correspondente.");
            home();
            if(!testing) QMessageBox::warning(this,"Erro ao carregar",reason+"\n"+path);
            return false;
        }
        if(!testing && screen->console==Jaguar){
            const auto warning=static_cast<JaguarSystem*>(core.get())->cartridgeWarning();
            if(!warning.empty()){
                QMessageBox box(QMessageBox::Warning,"Verifique o cartucho",
                    QString::fromStdString(warning),QMessageBox::NoButton,this);
                auto proceed=box.addButton("Abrir mesmo assim",QMessageBox::AcceptRole);
                box.setDefaultButton(box.addButton("Voltar à biblioteca",QMessageBox::RejectRole));
                box.exec();
                if(box.clickedButton()!=proceed){home(); return false;}
            }
        }
        if(screen->console==VCS && cfg.value("tv").toInt())
            static_cast<EmulatorCore*>(core.get())->setTVStandard(cfg.value("tv").toInt()==2?TVStandard::PAL:TVStandard::NTSC);
        if((screen->console!=Jaguar && screen->console!=CD) || !cfg.value("device").toString().isEmpty())
            core->initAudio(cfg.value("device").toString().toStdString());
        core->start();
        cfg.setValue("lastDir",f.absolutePath());
        recent.removeAll(path);
        recent.prepend(path);
        recent=recent.mid(0,20);
        cfg.setValue("recent",recent);
        pages->setCurrentWidget(screen);
        setWindowTitle(f.completeBaseName()+"  •  Íris Emulator");
        actions();
        apply();
        screen->setFocus();
        if(cfg.value("fullscreen").toBool()) setFull(true);
        if(screen->console==Lynx && !static_cast<LynxSystem*>(core.get())->biosFound() && !testing){
            QMessageBox::warning(this,"BIOS do Lynx","BIOS ausente. Escolha lynxboot.img em Configurações → Consoles e reinicie o jogo.");
        }
        return true;
    }
    void firstVisit(){if(!cfg.value("welcomed",false).toBool())welcome();}
    void smoke(QStringList files){
        if(files.isEmpty()){qApp->exit(2);return;}
        if(!play(files.takeFirst())){qApp->exit(3);return;}
        for(int delay:{780,1800,2900,4100,5600,6900}){
            if(screen->console!=Lynx && delay>2900) break;
            int key=screen->console==VCS?(delay==780?Qt::Key_F2:Qt::Key_Space):Qt::Key_Z;
            QTimer::singleShot(delay,this,[this,key]{input.setQtKeyState(key,true);});
            QTimer::singleShot(delay+160,this,[this,key]{input.setQtKeyState(key,false);});
        }
        QTimer::singleShot(screen->console==Lynx?20500:3700,this,[this,files]{
            input.setQtKeyState(Qt::Key_Up,true);
            bool pressed=(screen->console==Jaguar || screen->console==CD) ? input.pollJaguar().up :
                screen->console==Lynx ? input.pollLynx().up : input.poll().up;
            input.clearAllKeyStates();
            if(!pressed){qApp->exit(10);return;}
            QFile log(dataDir+"/audio.txt");
            if(log.open(QFile::Append)){
                QTextStream out(&log);
                out<<path<<" driver="<<SDL_GetCurrentAudioDriver()<<" active="<<IrisAudio::live()<<" samples="<<IrisAudio::count.load()<<" peak="<<qMax(maxPeak,IrisAudio::peak.load())<<" error="<<QString::fromStdString(IrisAudio::error)<<"\n";
            }
            pause->trigger();
            if(!screen->paused || screen->frame.isNull() || timer.isActive()){qApp->exit(4);return;}
            if(screen->console==Jaguar || screen->console==CD){
                debugger->show();updateDebug();grab().save(dataDir+"/debug.png");
                auto before=frames;
                auto buttons=debugger->findChildren<QPushButton*>();
                buttons.last()->click();
                if(frames!=before+1 || timer.isActive()){qApp->exit(11);return;}
                debugger->hide();
            }
            grab().save(dataDir+"/"+consoles[screen->console]+".png");
            pause->trigger();
            if(!timer.isActive()){qApp->exit(5);return;}
            if(screen->console==Lynx && (!core->saveState(stateFile().toStdString()) ||
                !core->loadState(stateFile().toStdString()))){qApp->exit(6);return;}
            reset->trigger();
            if(!core){qApp->exit(7);return;}
            stop->trigger();
            if(!files.isEmpty()){smoke(files);return;}
            testing=false;
            systems->setCurrentIndex(0);
            populate();
            if(auto item=games->topLevelItem(0)){
                favorite(item);
                nav->setCurrentRow(1);
                if(item->isHidden()){qApp->exit(9);return;}
                favorite(item);
                nav->setCurrentRow(0);
            }
            pages->currentWidget()->layout()->activate();
            grab().save(dataDir+"/library.png");
            welcome(true);
            systems->setCurrentIndex(1);toggleCovers(true);
            covers->doItemsLayout();
            grab().save(dataDir+"/covers.png");
            toggleCovers(false);
            Preferences dialog(cfg,input,this);
            dialog.setAttribute(Qt::WA_DontShowOnScreen);
            dialog.show();
            dialog.grab().save(dataDir+"/settings.png");
            dialog.pageIndex(3);
            dialog.grab().save(dataDir+"/controls.png");
            auto list=dialog.findChildren<QListWidget*>();
            for(auto view:list) if(view->count()==int(InputAction::Count)){
                if(view->currentRow()!=int(InputAction::JagA)){qApp->exit(12);return;}
            }
            auto pad=dialog.findChild<QComboBox*>("padType");
            for(int i:{1,2}){
                pad->setCurrentIndex(i);
                dialog.grab().save(dataDir+"/controls"+QString::number(i)+".png");
            }
            auto slider=dialog.findChild<QSlider*>();
            int expected=slider->value()==37?63:37;
            slider->setValue(expected);
            auto device=dialog.findChild<QComboBox*>("audioDevice");
            if(device->count()>1) device->setCurrentIndex(1);
            dialog.findChild<QDialogButtonBox*>()->buttons().first()->click();
            QSettings saved(cfg.fileName(),QSettings::IniFormat);
            if(saved.value("volume").toInt()!=expected || saved.value("device")!=device->currentData()){
                qApp->exit(8);
                return;
            }
            qApp->exit(0);
        });
    }
};
}

int main(int argc,char **argv){
    // FrameClock already paces the console. Avoid a second wait for vblank.
    auto format=QSurfaceFormat::defaultFormat();
    format.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);
    app.setApplicationName("Iris Emulator");
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget { color:#e6eaf5; font:10pt "Segoe UI"; }
        QMainWindow,QDialog,QStackedWidget,QMenu,QTabWidget::pane,QMessageBox {background:#111522;}
        #rail,QToolBar,QMenuBar,QStatusBar,QTabBar::tab {background:#1a2030;}
        QMenuBar::item:selected,QMenu::item:selected,QToolButton:hover,QToolButton:checked,QTabBar::tab:selected {background:#353e59;}
        #title {font:600 22pt "Segoe UI";}
        QPushButton,QComboBox,QLineEdit,QToolButton {background:#242d43;border:1px solid #37425b;border-radius:6px;padding:8px 13px;}
        QPushButton:hover,QComboBox:hover {background:#33425d;}
        #primary {background:#7966e9;color:white;border:1px solid #998fff;font-weight:600;}
        #primary:hover {background:#907afb;}
        QLineEdit:focus,QPushButton:focus {border:1px solid #9887ff;}
        QTreeWidget,QListWidget,QComboBox QAbstractItemView {background:#181e2e;alternate-background-color:#1c2334;border:none;outline:0;}
        QTreeWidget::item,QListWidget::item {padding:9px;}
        QTreeWidget::item:selected,QListWidget::item:selected {background:#393665;color:white;}
        QTreeWidget::item:hover,QListWidget::item:hover {background:#2c354d;}
        QHeaderView::section {background:#242c40;color:#b8c4da;border:0;padding:10px 8px;}
        QTabBar::tab,QMenu::item {padding:9px 14px;}
        QMenu::item:disabled,QToolButton:disabled {color:#777f98;}
        QToolBar {border:0;spacing:6px;padding:6px;}
        QToolTip {background:#252e44;color:white;}
    )");
    auto args=app.arguments().mid(1);
    bool smoke=args.value(0)=="--smoke";
    if(smoke) args.removeFirst();
    auto dir=smoke?QDir::currentPath()+"/qt-smoke":QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    JaguarHackDB::load((app.applicationDirPath()+"/data/jaguar_hacks.json").toStdString());
    Iris window(dir,smoke);
    if(smoke) window.setAttribute(Qt::WA_DontShowOnScreen);
    window.show();
    if(smoke) QTimer::singleShot(0,&window,[&]{window.smoke(args);});
    else if(!args.isEmpty()) window.play(args.first());
    else QTimer::singleShot(0,&window,&Iris::firstVisit);
    return app.exec();
}
