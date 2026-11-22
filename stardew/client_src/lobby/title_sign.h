//
// Created by lorenzopuchetta on 21/11/26.
//

#ifndef STARDEW_VALLEY_TITLE_SIGN_H
#define STARDEW_VALLEY_TITLE_SIGN_H
#include <QPixmap>
#include <QString>
#include <QWidget>
#include <QImage>

class TitleSign : public QWidget {
public:
    explicit TitleSign(QString text, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString text;
    QPixmap board;
};


#endif //STARDEW_VALLEY_TITLE_SIGN_H
