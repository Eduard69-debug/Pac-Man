#ifndef ENTITY_H
#define ENTITY_H

#include <QGraphicsItem>
#include <QPainter>
#include <QPoint>
#include <vector>
#include <string>
#include "GameConstants.h"

class Entity : public QGraphicsItem {
public:
    Entity(int startCol, int startRow, int speed);
    virtual ~Entity() = default;

    QRectF boundingRect() const override;
    QPoint gridPos() const;
    void resetPosition();

protected:
    bool canMove(Direction dir, const std::vector<std::string>& map) const;
    QPointF directionVector(Direction dir) const;
    bool isAlignedToGrid() const;

    int m_startCol;
    int m_startRow;
    int m_speed;
    Direction m_currentDir = Direction::None;
};

class Player : public Entity {
public:
    Player(int startCol, int startRow);

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
    void setNextDirection(Direction dir) { m_nextDir = dir; }
    Direction currentDirection() const { return m_currentDir; }

    void updateMovement(const std::vector<std::string>& map);
    void activatePowerMode();
    void updatePowerTimer(int deltaMs);
    bool isPoweredUp() const { return m_powerTimerMs > 0; }

private:
    Direction m_nextDir = Direction::None;
    int m_powerTimerMs = 0;
    int m_animTick = 0;
};

class Enemy : public Entity {
public:
    Enemy(int startCol, int startRow, QColor color);
    virtual ~Enemy() = default;

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
    void updateBehavior(const std::vector<std::string>& map, const Player* player);

protected:
    virtual QPoint calculateTargetTile(const Player* player) const = 0;
    Direction oppositeDirection(Direction dir) const;

    QColor m_baseColor;
};

class ChaserEnemy : public Enemy {
public:
    ChaserEnemy(int startCol, int startRow) : Enemy(startCol, startRow, Qt::red) {}
protected:
    QPoint calculateTargetTile(const Player* player) const override;
};

class AmbusherEnemy : public Enemy {
public:
    AmbusherEnemy(int startCol, int startRow) : Enemy(startCol, startRow, QColor(255, 182, 193)) {}
protected:
    QPoint calculateTargetTile(const Player* player) const override;
};

class PatrolEnemy : public Enemy {
public:
    PatrolEnemy(int startCol, int startRow) : Enemy(startCol, startRow, Qt::cyan) {}
protected:
    QPoint calculateTargetTile(const Player* player) const override;
};

class RandomEnemy : public Enemy {
public:
    RandomEnemy(int startCol, int startRow) : Enemy(startCol, startRow, QColor(255, 165, 0)) {}
protected:
    QPoint calculateTargetTile(const Player* player) const override;
};

#endif // ENTITY_H
