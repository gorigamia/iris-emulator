#pragma once
#include <QtWidgets>
#include <QtNetwork>
#include <memory>

class CoverView : public QListWidget {
    QNetworkAccessManager network;
    QHash<QString,QString> index;
    QSet<QString> pending;
    QHash<QString,QString> titles;
    unsigned generation=0;
    QString canonical(const QString& path) const{
        return titles.value(path,QFileInfo(path).completeBaseName());
    }
    QString root;
    QHash<QString,QString> bundled;
    bool automatic=false;
    QSet<QString> attempted;
    QString lookup(QString platform,QString name) const{
        if(platform=="Atari 2600") platform="2600";
        auto match=index.value(platform+norm(name));
        if(match.isEmpty())match=index.value(platform+norm(title(name).section(" - ",0,0)));
        return match;
    }
    static QString title(QString name){
        return name.section(" (",0,0).section(" [",0,0).trimmed();
    }
    static QString norm(QString name){
        return title(name).toCaseFolded().remove(QRegularExpression("[^a-z0-9]"));
    }
    QString target(const QString &path) const{
        return root+"/"+QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(),QCryptographicHash::Sha256).toHex())+".png";
    }
    void icon(QListWidgetItem *item){
        auto path=item->data(Qt::UserRole).toString();
        auto key=target(path);
        QPixmap image;
        if(!QPixmapCache::find(key,&image)){
            QFileInfo rom(path);
            QStringList options{key};
            auto console=item->data(Qt::UserRole+1).toString();
            for(auto ext:{".png",".jpg",".jpeg"}){
                options<<rom.absolutePath()+"/"+rom.completeBaseName()+ext
                       <<rom.absolutePath()+"/covers/"+rom.completeBaseName()+ext
                       <<root+"/"+rom.completeBaseName()+ext;
            }
            options<<bundled.value(console+norm(canonical(path)))
                   <<bundled.value(console+norm(title(canonical(path)).section(" - ",0,0)));
            for(auto file:options){
                if(file.isEmpty())continue;
                if(!QFileInfo::exists(file))continue;
                QImageReader reader(file);
                auto size=reader.size();
                if(!size.isValid()) continue;
                reader.setScaledSize(size.scaled(iconSize(),Qt::KeepAspectRatio));
                image=QPixmap::fromImage(reader.read());
                if(!image.isNull()) break;
            }
            if(image.isNull()){
                if(automatic && !attempted.contains(path) && !lookup(console,canonical(path)).isEmpty()){
                    attempted.insert(path);
                    QTimer::singleShot(0,this,[this,path,console]{if(automatic) download(path,console,true);});
                }
                image=QPixmap(iconSize());
                image.fill(QColor("#212738"));
                QPainter p(&image);
                p.fillRect(0,0,image.width(),7,item->data(Qt::UserRole+2).value<QColor>());
                p.setPen(Qt::white);
                auto font=p.font();font.setBold(true);font.setPixelSize(14);p.setFont(font);
                p.drawText(image.rect().adjusted(10,14,-10,-38),Qt::AlignCenter|Qt::TextWordWrap,item->text());
                p.setPen(item->data(Qt::UserRole+2).value<QColor>());
                font.setPixelSize(12);p.setFont(font);
                p.drawText(image.rect().adjusted(0,0,0,-13),Qt::AlignHCenter|Qt::AlignBottom,item->data(Qt::UserRole+1).toString().toUpper());
            }
            QPixmapCache::insert(key,image);
        }
        item->setIcon(image);
    }
    void refresh(QString path){
        QPixmapCache::remove(target(path));
        for(int i=0;i<count();++i) if(item(i)->data(Qt::UserRole)==path) icon(item(i));
    }
    void download(QString path, QString console,bool quiet=false){
        if(pending.contains(path))return;
        QString platform=console=="Atari 2600"?"2600":console;
        QString name=title(canonical(path));
        QString match=lookup(platform,name);
        if(match.isEmpty()){
            QMessageBox::information(this,"Capa","Título sem correspondência no índice. Use Escolher capa para adicionar uma imagem local.");
            return;
        }
        auto url=QUrl("https://raw.githubusercontent.com/libretro-thumbnails/Atari_-_"+platform+"/master/Named_Boxarts/");
        url.setPath(url.path()+match);
        QNetworkRequest request(url);
        request.setTransferTimeout(15000);
        pending.insert(path);
        auto reply=network.get(request);
        connect(reply,&QNetworkReply::finished,this,[this,reply,path,quiet]{
            pending.remove(path);
            reply->deleteLater();
            auto data=reply->readAll();
            QSaveFile file(target(path));
            if(reply->error()!=QNetworkReply::NoError || data.size()>16000000 || QImage::fromData(data,"PNG").isNull()
               || !file.open(QFile::WriteOnly) || file.write(data)!=data.size() || !file.commit()){
                if(!quiet) QMessageBox::warning(this,"Capa","Não foi possível obter ou salvar a imagem. "+reply->errorString());
            }else refresh(path);
        });
    }
    void paintEvent(QPaintEvent *e) override {
        for(int i=0;i<count();++i){
            auto it=item(i);
            if(it->icon().isNull() && visualItemRect(it).intersects(viewport()->rect())) icon(it);
        }
        QListWidget::paintEvent(e);
    }
public:
    std::function<void(QString)> favorite;
    CoverView(){
        setViewMode(IconMode); setMovement(Static); setResizeMode(Adjust);
        setIconSize({144,188});setGridSize({178,244});
        setUniformItemSizes(true);setWordWrap(false);setTextElideMode(Qt::ElideRight);
        setVerticalScrollMode(ScrollPerPixel);
        for(QString platform:{"Jaguar","2600","Lynx"}){
            QFile file(":/"+platform+".list");
            file.open(QFile::ReadOnly);
            while(!file.atEnd()){
                auto name=QString::fromUtf8(file.readLine()).trimmed();
                auto key=platform+norm(QFileInfo(name).completeBaseName());
                if(!index.contains(key) || name.contains("(World)") || name.contains("(USA)")) index[key]=name;
            }
        }
        setContextMenuPolicy(Qt::CustomContextMenu);
        connect(this,&QWidget::customContextMenuRequested,this,[this](QPoint pos){
            auto it=itemAt(pos);if(!it)return;
            auto path=it->data(Qt::UserRole).toString();
            auto console=it->data(Qt::UserRole+1).toString();
            QMenu menu;
            auto local=menu.addAction("Escolher capa…");
            auto fetch=menu.addAction("Baixar capa do Libretro");
            fetch->setEnabled(console!="Jaguar CD");
            auto star=menu.addAction("Alternar favorito");
            auto action=menu.exec(viewport()->mapToGlobal(pos));
            if(action==local){
                auto file=QFileDialog::getOpenFileName(this,"Escolher capa",{},"Imagens (*.png *.jpg *.jpeg)");
                if(file.isEmpty())return;
                QImage img(file);
                if(img.isNull() || !img.save(target(path))) QMessageBox::warning(this,"Capa","Não foi possível salvar a imagem.");
                else refresh(path);
            }else if(action==fetch) download(path,console);
            else if(action==star && favorite) favorite(path);
        });
    }
    void setAutomatic(bool enabled){
        automatic=enabled;
        attempted.clear();
        for(int i=0;i<count();++i){
            QPixmapCache::remove(target(item(i)->data(Qt::UserRole).toString()));
            item(i)->setIcon(QIcon());
        }
        viewport()->update();
    }
    void setDirectory(QString dir){
        root=dir;QDir().mkpath(dir);
        for(QString platform:{"Jaguar","Lynx","2600"}){
            QDir collection(QCoreApplication::applicationDirPath()+"/data/covers/"+platform);
            for(auto name:collection.entryInfoList({"*.png","*.jpg"},QDir::Files))
                bundled[(platform=="2600"?"Atari 2600":platform)+norm(name.completeBaseName())]=name.absoluteFilePath();
        }
    }
    void identify(QTreeWidget* tree,std::function<void()> done){
        using Matches=QHash<QString,QString>;
        QStringList files;
        const auto revision=++generation;
        for(int i=0;i<tree->topLevelItemCount();++i){
            auto row=tree->topLevelItem(i);
            if(row->text(2)!="Jaguar CD") files<<row->data(1,Qt::UserRole).toString();
        }
        if(files.isEmpty())return;
        auto found=std::make_shared<Matches>();
        auto worker=QThread::create([files,found,cache=root+"/catalog.ini"]{
            QFile db(":/game_catalog.tsv");
            if(!db.open(QIODevice::ReadOnly))return;
            Matches names;
            while(!db.atEnd()){
                auto parts=QString::fromUtf8(db.readLine()).trimmed().split('\t');
                if(parts.size()==3) names.insert(parts[0],parts[1]+"\t"+parts[2]);
            }
            QSettings stored(cache,QSettings::IniFormat);
            for(auto path:files){
                QFileInfo info(path);
                if(info.size()>16*1024*1024)continue;
                auto id=QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(),QCryptographicHash::Sha256).toHex());
                auto stamp=QString::number(info.size())+"-"+QString::number(info.lastModified().toMSecsSinceEpoch())+"/";
                auto value=stored.value(id).toString();
                if(!value.startsWith(stamp)){
                    QFile rom(path);
                    QCryptographicHash sha(QCryptographicHash::Sha1);
                    if(!rom.open(QIODevice::ReadOnly) || !sha.addData(&rom)) continue;
                    value=stamp+QString::fromLatin1(sha.result().toHex());
                    stored.setValue(id,value);
                }
                auto name=names.value(value.mid(stamp.size()));
                if(!name.isEmpty()) found->insert(path,name);
            }
        });
        connect(worker,&QThread::finished,worker,&QObject::deleteLater);
        connect(worker,&QThread::finished,this,[this,tree,found,revision,done]{
            if(revision!=generation)return;
            bool sort=tree->isSortingEnabled();
            tree->setSortingEnabled(false);
            titles.clear();
            for(int i=0;i<tree->topLevelItemCount();++i){
                auto row=tree->topLevelItem(i);
                auto path=row->data(1,Qt::UserRole).toString();
                auto parts=found->value(path).split('\t');
                if(parts.size()!=2 || row->text(2)!=parts[0])continue;
                titles[path]=parts[1];
                row->setText(1,parts[1]);
                QPixmapCache::remove(target(path));
            }
            tree->setSortingEnabled(sort);
            done();
        });
        worker->start(QThread::LowPriority);
    }
    void rebuild(QTreeWidget *tree){
        clear();
        for(int i=0;i<tree->topLevelItemCount();++i){
            auto row=tree->topLevelItem(i);
            if(row->isHidden())continue;
            auto item=new QListWidgetItem(title(row->text(1)),this);
            item->setSizeHint({172,230});
            item->setToolTip(row->text(1)+"\nClique com o botão direito para escolher a capa.");
            item->setData(Qt::UserRole,row->data(1,Qt::UserRole));
            item->setData(Qt::UserRole+1,row->text(2));
            item->setData(Qt::UserRole+2,row->foreground(2).color());
        }
    }
};
