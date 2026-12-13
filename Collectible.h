#ifndef COLLECTIBLE_H
#define COLLECTIBLE_H

#include <QGraphicsItem>
#include <QPainter>
#include "GameConstants.h"

class Collectible : public QGraphicsItem {
public:
    Collectible(int col, int row, int points) : m_points(points) {
        setPos(col * Config::TILE_SIZE, row * Config::TILE_SIZE);
    }
    virtual ~Collectible() = default;

    QRectF boundingRect() const override {
        return QRectF(0, 0, Config::TILE_SIZE, Config::TILE_SIZE);
    }

    int points() const { return m_points; }
    virtual bool grantsPowerUp() const { return false; }

protected:
    int m_points;
};

class SimpleDot : public Collectible {
public:
    SimpleDot(int col, int row) : Collectible(col, row, 10) {}

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(QColor(255, 218, 185));
        painter->setPen(Qt::NoPen);
        double r = 3.5;
        painter->drawEllipse(QPointF(Config::TILE_SIZE / 2.0, Config::TILE_SIZE / 2.0), r, r);
    }
};

class PowerPellet : public Collectible {
public:
    PowerPellet(int col, int row) : Collectible(col, row, 50) {}

    bool grantsPowerUp() const override { return true; }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(QColor(255, 105, 180));
        painter->setPen(Qt::NoPen);
        double r = 8.0;
        painter->drawEllipse(QPointF(Config::TILE_SIZE / 2.0, Config::TILE_SIZE / 2.0), r, r);
    }
};

#endif // COLLECTIBLE_H
