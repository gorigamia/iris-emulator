#pragma once
#include <QtWidgets>
#include "input/SDLInput.h"

class PadPhoto final : public QWidget {
    QImage photo;
    QMap<int,QPointF> spots;
    QRectF bounds;
    int selected=-1;
    QPointF project(QPointF p) const{
        return bounds.topLeft()+QPointF(p.x()*bounds.width(),p.y()*bounds.height());
    }
public:
    std::function<void(int)> choose;
    explicit PadPhoto(){
        setMinimumSize(316,260);
        setCursor(Qt::PointingHandCursor);
    }
    void mark(int index){selected=index;update();}
    void showConsole(int index){
        spots.clear();
        QString name=QStringList{"Atari-Jaguar-Controller-wCord.jpg","Atari-Lynx-II-Handheld-Angled.png","Atari-2600-Joystick.jpg"}[index];
        QImageReader reader(":/pads/"+name);
        auto size=reader.size();
        if(size.width()>1600) reader.setScaledSize(size.scaled(1600,1600,Qt::KeepAspectRatio));
        photo=reader.read();
        auto point=[&](InputAction key,double x,double y){spots[int(key)]={x,y};};
        auto arrows=[&](InputAction first,double x,double y,double dx,double dy){
            int i=int(first);
            spots[i]={x,y-dy};spots[i+1]={x,y+dy};spots[i+2]={x-dx,y};spots[i+3]={x+dx,y};
        };
        using A=InputAction;
        if(index==0){
            // Frame the controller without the cable and connector.
            photo=photo.copy(0,photo.height()*100/638,photo.width()*520/1050,photo.height()*470/638);
            arrows(A::JagUp,.25,.346,.063,.06);
            point(A::JagA,.695,.15);point(A::JagB,.665,.24);point(A::JagC,.64,.335);
            point(A::JagOption,.501,.351);point(A::JagPause,.429,.374);
            for(int i=0;i<12;++i)
                spots[int(A::Jag1)+i]={double(225+54*(i%3)+8*(i/3))/520,double(271-15*(i%3)+37*(i/3))/470};
        }else if(index==1){
            arrows(A::LynxUp,.15,.245,.048,.069);
            point(A::LynxA,.77,.77);point(A::LynxB,.696,.69);
            point(A::LynxLeftShoulder,.73,.375);point(A::LynxRightShoulder,.67,.54);point(A::LynxStart,.70,.46);
        }else{
            arrows(A::Up,.512,.41,.19,.17);
            point(A::Fire,.18,.55);
        }
        update();
    }
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
        p.setBrush(QColor("#f5f5f6"));p.setPen(Qt::NoPen);
        p.drawRoundedRect(rect(),12,12);
        if(photo.isNull())return;
        bounds=QRectF(QPointF(),photo.size().scaled(size()-QSize(20,20),Qt::KeepAspectRatio));
        bounds.moveCenter(rect().center());
        p.drawImage(bounds,photo);
        for(auto it=spots.begin();it!=spots.end();++it){
            auto pt=project(it.value());
            bool on=it.key()==selected || (selected>=5 && selected<=9 && selected-5==it.key());
            p.setBrush(on?QColor(255,164,10,120):QColor(0,0,0,105));
            p.setPen(QPen(on?QColor("#ffb522"):QColor(255,255,255,175),on?4:1));
            int radius=on?12:4;
            p.drawEllipse(pt,radius,radius);
        }
    }
    void mousePressEvent(QMouseEvent *e) override{
        double distance=25;
        int best=-1;
        for(auto it=spots.begin();it!=spots.end();++it){
            auto d=QLineF(e->position(),project(it.value())).length();
            if(d<distance){distance=d;best=it.key();}
        }
        if(best>=0 && choose) choose(best);
    }
};
