#pragma once
#include <QtWidgets>
#include "PadPhoto.h"
#include <cmath>
#include "input/SDLInput.h"

// Capture keyboard events directly. SDL has no native window in the Qt frontend.
class KeyCapture : public QDialog {
public:
    InputBinding binding;
    SDLInput &input;
    KeyCapture(SDLInput &pad, QWidget *parent) : QDialog(parent), input(pad) {
        setWindowTitle("Alterar comando");
        auto layout = new QVBoxLayout(this);
        layout->addWidget(new QLabel("Pressione uma tecla ou botão do controle. Esc cancela."));
        auto poll=new QTimer(this);
        connect(poll,&QTimer::timeout,this,[this]{
            binding=input.pollForBinding(false,true);
            if(binding.isValid()) accept();
        });
        poll->start(35);
        input.clearAllKeyStates();
    }
    void keyPressEvent(QKeyEvent *e) override {
        if (e->key() == Qt::Key_Escape) return reject();
        if (e->key()==Qt::Key_Control || e->key()==Qt::Key_Alt || e->isAutoRepeat() || (e->key() >= Qt::Key_F5 && e->key() <= Qt::Key_F12)) return;
        input.setQtKeyState(e->key(), true);
        binding = input.pollForBinding(true, false);
        input.clearAllKeyStates();
        if (binding.isValid()) accept();
        else setWindowTitle("Tecla indisponível");
    }
};

class Preferences : public QDialog {
    QSettings &cfg;
    SDLInput &input;
    QTabWidget *tabs = new QTabWidget;
    QHash<QString,QComboBox*> combos;
    QHash<QString,QCheckBox*> checks;
    QComboBox *device = new QComboBox;
    QSlider *volume = new QSlider(Qt::Horizontal);
    QLineEdit *jagBios = new QLineEdit;
    QLineEdit *bios = new QLineEdit;
    QListWidget *folders = new QListWidget;
    QListWidget *keys = new QListWidget;
    QVector<InputBinding> bindings,pads;
    QFormLayout *page(QString title) {
        auto tab = new QWidget;
        tabs->addTab(tab,title);
        auto form = new QFormLayout(tab);
        form->setContentsMargins(22,24,22,20);
        form->setSpacing(16);
        return form;
    }
    void choice(QFormLayout *form, QString key, QString label, QStringList options) {
        auto box = combos[key] = new QComboBox;
        box->addItems(options);
        box->setCurrentIndex(qBound(0,cfg.value(key,0).toInt(),box->count()-1));
        form->addRow(label,box);
    }
    void check(QFormLayout *form, QString key, QString label, bool initial=false) {
        auto box = checks[key] = new QCheckBox(label);
        box->setChecked(cfg.value(key,initial).toBool());
        form->addRow(box);
    }
    void keyLabel(int i) {
        auto name = QString::fromUtf8(SDLInput::actionName(InputAction(i)));
        name.remove("Jaguar ").remove("Lynx ");
        name.replace("Up","Cima").replace("Down","Baixo").replace("Left","Esquerda").replace("Right","Direita")
            .replace("L Shoulder","Opção 1").replace("R Shoulder","Opção 2").replace("Fire","Disparo")
            .replace("Start","Pausa").replace("Star","✱").replace("Hash","#").replace("Pause","Pausa")
            .replace("P0 Difficulty","Dificuldade").replace("Color/B&W","Cor / P&B");
        QString pad="—";
        if(pads[i].type==InputBinding::Type::GamepadButton){
            static const QStringList names={"A","B","X","Y","Voltar","Guia","Iniciar","L3","R3","LB","RB","Direcional ↑","Direcional ↓","Direcional ←","Direcional →"};
            pad=names.value(pads[i].code,"Botão "+QString::number(pads[i].code));
        } else if(pads[i].type==InputBinding::Type::GamepadAxis){
            static const QStringList axes={"Analógico E horizontal","Analógico E vertical","Analógico D horizontal","Analógico D vertical","LT","RT"};
            pad=axes.value(pads[i].code,"Eixo "+QString::number(pads[i].code))+(pads[i].direction>0?" +":" −");
        }
        auto key=bindings[i].toDisplayString();
        static const QHash<QString,QString> labels={{"Up","↑"},{"Down","↓"},{"Left","←"},{"Right","→"},{"Return","Enter"},{"Space","Espaço"}};
        keys->item(i)->setText(name+"   ·   "+labels.value(key,key)+"   ·   "+pad);
        keys->item(i)->setToolTip(keys->item(i)->text());
    }
public:
    void controllerIndex(int i){findChild<QComboBox*>("padType")->setCurrentIndex(i);}
    void pageIndex(int i){tabs->setCurrentIndex(i);}
    Preferences(QSettings &settings, SDLInput &pad, QWidget *parent)
        : QDialog(parent),cfg(settings),input(pad) {
        setWindowTitle("Configurações");
        resize(814,600);
        auto layout = new QVBoxLayout(this);
        tabs->setUsesScrollButtons(false);
        layout->addWidget(tabs);
        auto video = page("Vídeo");
        choice(video,"renderer","Saída ao reiniciar",{"OpenGL • RivaTuner (RTSS)","Software • Qt"});
        choice(video,"aspect","Proporção",{"Automática (TV 4:3 ou Lynx nativo)","Pixels originais","Preencher janela","Escala inteira"});
        choice(video,"filter","Filtro",{"Pixels nítidos","Suavização bilinear"});
        check(video,"lines","Simular linhas de varredura");
        check(video,"stats","Mostrar taxa de emulação na imagem");
        check(video,"fullscreen","Iniciar jogos em tela cheia");
        check(video,"background","Pausar ao sair da janela",true);
        auto sound = page("Áudio");
        check(sound,"mute","Silenciar todos os consoles");
        volume->setRange(0,100);
        auto row = new QHBoxLayout;
        auto number = new QLabel;
        connect(volume,&QSlider::valueChanged,this,[number](int v){number->setText(QString::number(v)+" %");});
        volume->setValue(cfg.value("volume",80).toInt());
        number->setText(QString::number(volume->value())+" %");
        row->addWidget(volume);
        row->addWidget(number);
        sound->addRow("Volume",row);
        device->setObjectName("audioDevice");
        device->addItem("Padrão do sistema",QString());
        for(int i=0;i<SDL_GetNumAudioDevices(0);++i){
            auto name=QString::fromUtf8(SDL_GetAudioDeviceName(i,0));
            if(!name.isEmpty()) device->addItem(name,name);
        }
        device->setCurrentIndex(qMax(0,device->findData(cfg.value("device"))));
        sound->addRow("Saída",device);
        auto listen=new QPushButton("Testar saída");
        auto result=new QLabel;
        sound->addRow(listen,result);
        connect(listen,&QPushButton::clicked,this,[=]{
            if(!volume->value() || checks["mute"]->isChecked()){
                result->setText("Desative o silêncio e aumente o volume.");
                return;
            }
            SDL_AudioSpec spec{};
            spec.freq=48000;spec.channels=2;spec.samples=512;spec.format=AUDIO_S16SYS;
            auto name=device->currentData().toString().toUtf8();
            auto id=SDL_OpenAudioDevice(name.isEmpty()?nullptr:name.constData(),0,&spec,nullptr,0);
            if(!id){result->setText(QString::fromUtf8(SDL_GetError()));return;}
            QVector<qint16> tone(48000);
            for(int i=0;i<24000;++i){
                auto v=40*volume->value()*std::sin(6.2831853*660*i/48000)*std::sin(3.1415926*i/24000);
                tone[i*2]=tone[i*2+1]=qint16(v);
            }
            bool ok=SDL_QueueAudio(id,tone.data(),tone.size()*2)==0;
            SDL_PauseAudioDevice(id,0);
            result->setText(ok?"Tom enviado à saída selecionada.":QString::fromUtf8(SDL_GetError()));
            listen->setEnabled(false);
            QTimer::singleShot(680,this,[listen]{listen->setEnabled(true);});
            QTimer::singleShot(650,qApp,[id]{SDL_CloseAudioDevice(id);});
        });
        sound->addRow(new QLabel("Se a saída estiver indisponível, o emulador tentará usar a padrão."));
        auto system = page("Consoles");
        choice(system,"region","Jaguar • Região",{"NTSC (59,94 Hz)","PAL (50 Hz)"});
        choice(system,"blitter","Jaguar • Blitter",{"Automático por jogo","Preciso","Rápido"});
        choice(system,"jagSpeed","Jaguar • CPU e GPU",{"Original (100%)","125%","150%","200%"});
        choice(system,"jagBoot","Jaguar • Inicialização",{"BIOS integrada M","BIOS integrada K","BIOS de arquivo","Direta (sem introdução)"});
        jagBios->setText(cfg.value("jagBios").toString());
        jagBios->setPlaceholderText("ROM de inicialização do Jaguar");
        auto browseJag=new QPushButton("Procurar…");
        auto jagRow=new QHBoxLayout;
        jagRow->addWidget(jagBios);
        jagRow->addWidget(browseJag);
        system->addRow("Jaguar • BIOS",jagRow);
        connect(browseJag,&QPushButton::clicked,this,[this]{
            auto name=QFileDialog::getOpenFileName(this,"BIOS do Jaguar",jagBios->text(),"BIOS (*.rom *.bin *.j64);;Todos (*)");
            if(!name.isEmpty()){jagBios->setText(name);combos["jagBoot"]->setCurrentIndex(2);}
        });
        choice(system,"tv","Atari 2600 • Região",{"Automática","NTSC","PAL"});
        bios->setText(cfg.value("bios").toString());
        bios->setPlaceholderText("Busca automática");
        bios->setClearButtonEnabled(true);
        auto file = new QPushButton("Procurar…");
        connect(file,&QPushButton::clicked,this,[this]{
            auto path = QFileDialog::getOpenFileName(this,"BIOS do Lynx",bios->text(),"BIOS (*.img *.rom *.lnx *.mig);;Todos (*)");
            if(!path.isEmpty()) bios->setText(path);
        });
        auto biosRow = new QHBoxLayout;
        biosRow->addWidget(bios);
        biosRow->addWidget(file);
        system->addRow("Lynx • BIOS",biosRow);
        system->addRow(new QLabel("Estas opções entram em vigor ao abrir ou reiniciar o jogo."));
        auto control = page("Controles");
        auto console = new QComboBox;
        console->setObjectName("padType");
        console->addItems({"Jaguar","Lynx","Atari 2600"});
        console->setItemText(0,"Jaguar e Jaguar CD");
        control->addRow("Controle original",console);
        auto photo=new PadPhoto;
        auto group=new QHBoxLayout;
        group->setSpacing(16);
        group->addWidget(photo,3);
        auto assigned=new QVBoxLayout;
        assigned->setSpacing(4);
        assigned->addWidget(new QLabel("   Ação    ·    Teclado    ·    Controle"));
        assigned->addWidget(keys);
        group->addLayout(assigned,3);
        control->addRow(group);
        control->setVerticalSpacing(10);
        keys->setMinimumHeight(256);
        photo->choose=[this](int i){keys->setCurrentRow(i);keys->scrollToItem(keys->item(i));};
        connect(keys,&QListWidget::currentRowChanged,photo,&PadPhoto::mark);
        for(int i=0;i<int(InputAction::Count);++i){
            bindings.append(input.getBinding(InputAction(i)));
            pads.append(input.padBindings[i]);
            keys->addItem("");
            keyLabel(i);
        }
        auto filter = [this,photo](int index){
            photo->showConsole(index);
            for(int i=0;i<bindings.size();++i){
                auto a=InputAction(i);
                keys->item(i)->setHidden(index!=(isJaguarAction(a)?0:isLynxAction(a)?1:2));
            }
            keys->setCurrentRow(index==0?int(InputAction::JagA):index==1?int(InputAction::LynxA):int(InputAction::Fire));
        };
        connect(console,&QComboBox::currentIndexChanged,this,filter);
        filter(0);
        auto change=new QPushButton("Alterar botão selecionado");
        change->setObjectName("primary");
        connect(change,&QPushButton::clicked,this,[this]{
            if(keys->currentItem()) keys->itemActivated(keys->currentItem());
        });
        auto editRow=new QHBoxLayout;
        editRow->addWidget(new QLabel("Escolha o botão na foto ou na lista."),1);
        editRow->addWidget(change);
        control->addRow(editRow);
        connect(keys,&QListWidget::itemActivated,this,[this](QListWidgetItem *item){
            KeyCapture dialog(input,this);
            if(dialog.exec()){
                int i=keys->row(item);
                auto &map=dialog.binding.type==InputBinding::Type::Keyboard ? bindings:pads;
                for(int j=0;j<map.size();++j){
                    if(i==j || keys->item(j)->isHidden())continue;
                    if(map[j].toSettingsString()==dialog.binding.toSettingsString()){
                        map[j]=map[i];keyLabel(j);break;
                    }
                }
                map[i]=dialog.binding;
                keyLabel(i);
            }
        });
        auto reset = new QPushButton("Restaurar controles deste console");
        connect(reset,&QPushButton::clicked,this,[this]{
            for(int i=0;i<bindings.size();++i) if(!keys->item(i)->isHidden()){
                pads[i]=SDLInput::defaultPad(InputAction(i));
                bindings[i]=SDLInput::defaultBinding(InputAction(i));
                keyLabel(i);
            }
        });
        control->addRow(reset);
        control->addRow(new QLabel("Controle SDL • "+(input.hasGamepad()?input.gamepadName():QString("Nenhum conectado"))));
        auto library = page("Pastas");
        folders->addItems(cfg.value("folders").toStringList());
        library->addRow(folders);
        auto add = new QPushButton("Adicionar pasta…");
        auto remove = new QPushButton("Remover da biblioteca");
        connect(add,&QPushButton::clicked,this,[this]{
            auto dir=QFileDialog::getExistingDirectory(this,"Pasta de jogos");
            if(!dir.isEmpty() && folders->findItems(dir,Qt::MatchExactly).isEmpty()) folders->addItem(dir);
        });
        connect(remove,&QPushButton::clicked,this,[this]{delete folders->takeItem(folders->currentRow());});
        library->addRow(add,remove);
        auto buttons = new QDialogButtonBox;
        auto save = buttons->addButton("Salvar",QDialogButtonBox::AcceptRole);
        save->setObjectName("primary");
        buttons->addButton("Cancelar",QDialogButtonBox::RejectRole);
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,this,[this]{
            if(combos["jagBoot"]->currentIndex()==2){
                QFile rom(jagBios->text().trimmed());
                QByteArray header;
                if(rom.open(QIODevice::ReadOnly) && rom.size()==131072) header=rom.read(8);
                if(header.size()!=8 || header[4]!=0 || (header[5]&0xfe)!=0xe0 || (header[7]&1)){
                    QMessageBox::warning(this,"BIOS do Jaguar","Escolha uma BIOS de 128 KiB com vetor de inicialização válido ou use a BIOS integrada.");
                    return;
                }
            }
            auto path=bios->text().trimmed();
            if(!path.isEmpty() && (!QFileInfo(path).isFile() || QFileInfo(path).size()!=512)){
                QMessageBox::warning(this,"BIOS do Lynx","Selecione uma BIOS de 512 bytes ou limpe o campo para usar a busca automática.");
                return;
            }
            for(auto k:checks.keys()) cfg.setValue(k,checks[k]->isChecked());
            for(auto k:combos.keys()) cfg.setValue(k,combos[k]->currentIndex());
            cfg.setValue("device",device->currentData());
            cfg.setValue("volume",volume->value());
            cfg.setValue("bios",path);
            cfg.setValue("jagBios",jagBios->text().trimmed());
            QStringList paths;
            for(int i=0;i<folders->count();++i) paths<<folders->item(i)->text();
            cfg.setValue("folders",paths);
            for(int i=0;i<bindings.size();++i){
                input.setBinding(InputAction(i),bindings[i]);
                input.padBindings[i]=pads[i];
                cfg.setValue("pad/"+QString::number(i),pads[i].toSettingsString());
                cfg.setValue("keys/"+QString::number(i),bindings[i].toSettingsString());
            }
            cfg.sync();
            if(cfg.status()!=QSettings::NoError) QMessageBox::warning(this,"Configurações","Não foi possível gravar as preferências em disco.");
            accept();
        });
        layout->addWidget(buttons);
    }
};
