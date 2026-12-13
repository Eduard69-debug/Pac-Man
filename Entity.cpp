#include "Entity.h"
#include <QGraphicsScene>
#include <QRandomGenerator>
#include <cmath>
#include <limits>
#include <algorithm>

Entity::Entity(int startCol, int startRow, int speed)
    : m_startCol(startCol), m_startRow(startRow), m_speed(speed) {
    resetPosition();
}

QRectF Entity::boundingRect() const {
    return QRectF(0, 0, Config::TILE_SIZE, Config::TILE_SIZE);
}

QPoint Entity::gridPos() const {
    int col = qRound(x() / Config::TILE_SIZE);
    int row = qRound(y() / Config::TILE_SIZE);
    return QPoint(col, row);
}

void Entity::resetPosition() {
    setPos(m_startCol * Config::TILE_SIZE, m_startRow * Config::TILE_SIZE);
    m_currentDir = Direction::None;
}

bool Entity::isAlignedToGrid() const {
    return (static_cast<int>(x()) % Config::TILE_SIZE == 0) &&
           (static_cast<int>(y()) % Config::TILE_SIZE == 0);
}

QPointF Entity::directionVector(Direction dir) const {
    switch (dir) {
        case Direction::Up:    return QPointF(0, -1);
        case Direction::Down:  return QPointF(0, 1);
        case Direction::Left:  return QPointF(-1, 0);
        case Direction::Right: return QPointF(1, 0);
        default:               return QPointF(0, 0);
    }
}

bool Entity::canMove(Direction dir, const std::vector<std::string>& map) const {
    if (dir == Direction::None) return false;
    QPoint current = gridPos();
    QPointF vec = directionVector(dir);
    int nextCol = current.x() + static_cast<int>(vec.x());
    int nextRow = current.y() + static_cast<int>(vec.y());

    if (nextCol < 0 || nextCol >= Config::COLS) return true;
    if (nextRow < 0 || nextRow >= Config::ROWS) return false;

    return map[nextRow][nextCol] != '#';
}

Player::Player(int startCol, int startRow)
    : Entity(startCol, startRow, Config::PLAYER_SPEED) {}

void Player::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(isPoweredUp() ? QColor(255, 255, 100) : Qt::yellow);
    painter->setPen(Qt::NoPen);

    int mouthAngle = (m_animTick / 4) % 2 == 0 ? 35 : 10;
    int startAngle = 0;

    switch (m_currentDir) {
        case Direction::Right: startAngle = mouthAngle; break;
        case Direction::Up:    startAngle = 90 + mouthAngle; break;
        case Direction::Left:  startAngle = 180 + mouthAngle; break;
        case Direction::Down:  startAngle = 270 + mouthAngle; break;
        default:               startAngle = mouthAngle; break;
    }

    QRectF rect(2, 2, Config::TILE_SIZE - 4, Config::TILE_SIZE - 4);
    painter->drawPie(rect, startAngle * 16, (360 - 2 * mouthAngle) * 16);
}

void Player::updateMovement(const std::vector<std::string>& map) {
    if (isAlignedToGrid()) {
        if (x() < 0) setX((Config::COLS - 1) * Config::TILE_SIZE);
        else if (x() >= Config::COLS * Config::TILE_SIZE) setX(0);

        if (m_nextDir != Direction::None && canMove(m_nextDir, map)) {
            m_currentDir = m_nextDir;
        }
        if (!canMove(m_currentDir, map)) {
            m_currentDir = Direction::None;
        }
    }

    if (m_currentDir != Direction::None) {
        QPointF vec = directionVector(m_currentDir);
        moveBy(vec.x() * m_speed, vec.y() * m_speed);
        m_animTick++;
    }
    update();
}

void Player::activatePowerMode() {
    m_powerTimerMs = Config::POWER_DURATION_MS;
}

void Player::updatePowerTimer(int deltaMs) {
    if (m_powerTimerMs > 0) {
        m_powerTimerMs = std::max(0, m_powerTimerMs - deltaMs);
    }
}

Enemy::Enemy(int startCol, int startRow, QColor color)
    : Entity(startCol, startRow, Config::ENEMY_SPEED), m_baseColor(color) {}

void Enemy::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);

    QColor bodyColor = m_baseColor;
    if (scene()) {
        for (QGraphicsItem* item : scene()->items()) {
            if (auto* player = dynamic_cast<Player*>(item)) {
                if (player->isPoweredUp()) {
                    bodyColor = QColor(30, 60, 220);
                }
                break;
            }
        }
    }

    painter->setBrush(bodyColor);
    painter->setPen(Qt::NoPen);

    QRectF headRect(3, 3, Config::TILE_SIZE - 6, Config::TILE_SIZE - 6);
    painter->drawChord(headRect, 0, 180 * 16);
    painter->drawRect(QRectF(3, Config::TILE_SIZE / 2.0, Config::TILE_SIZE - 6, Config::TILE_SIZE / 2.0 - 3));

    painter->setBrush(Qt::white);
    painter->drawEllipse(QPointF(9, 11), 3, 4);
    painter->drawEllipse(QPointF(19, 11), 3, 4);
    painter->setBrush(Qt::black);
    painter->drawEllipse(QPointF(10, 11), 1.5, 2);
    painter->drawEllipse(QPointF(20, 11), 1.5, 2);
}

Direction Enemy::oppositeDirection(Direction dir) const {
    switch (dir) {
        case Direction::Up:    return Direction::Down;
        case Direction::Down:  return Direction::Up;
        case Direction::Left:  return Direction::Right;
        case Direction::Right: return Direction::Left;
        default:               return Direction::None;
    }
}

void Enemy::updateBehavior(const std::vector<std::string>& map, const Player* player) {
    if (isAlignedToGrid()) {
        if (x() < 0) setX((Config::COLS - 1) * Config::TILE_SIZE);
        else if (x() >= Config::COLS * Config::TILE_SIZE) setX(0);

        std::vector<Direction> validDirs;
        Direction allDirs[] = {Direction::Up, Direction::Down, Direction::Left, Direction::Right};

        for (Direction d : allDirs) {
            if (d != oppositeDirection(m_currentDir) && canMove(d, map)) {
                validDirs.push_back(d);
            }
        }

        if (validDirs.empty() && canMove(oppositeDirection(m_currentDir), map)) {
            validDirs.push_back(oppositeDirection(m_currentDir));
        }

        if (!validDirs.empty()) {
            if (player->isPoweredUp()) {
                Direction bestDir = validDirs[0];
                double maxDist = -1.0;
                QPoint pPos = player->gridPos();

                for (Direction d : validDirs) {
                    QPointF vec = directionVector(d);
                    QPoint nextTile = gridPos() + QPoint(static_cast<int>(vec.x()), static_cast<int>(vec.y()));
                    double dist = std::hypot(nextTile.x() - pPos.x(), nextTile.y() - pPos.y());
                    if (dist > maxDist) {
                        maxDist = dist;
                        bestDir = d;
                    }
                }
                m_currentDir = bestDir;
            } else {
                QPoint target = calculateTargetTile(player);
                Direction bestDir = validDirs[0];
                double minDist = std::numeric_limits<double>::max();

                for (Direction d : validDirs) {
                    QPointF vec = directionVector(d);
                    QPoint nextTile = gridPos() + QPoint(static_cast<int>(vec.x()), static_cast<int>(vec.y()));
                    double dist = std::hypot(nextTile.x() - target.x(), nextTile.y() - target.y());
                    if (dist < minDist) {
                        minDist = dist;
                        bestDir = d;
                    }
                }
                m_currentDir = bestDir;
            }
        }
    }

    if (m_currentDir != Direction::None) {
        QPointF vec = directionVector(m_currentDir);
        moveBy(vec.x() * m_speed, vec.y() * m_speed);
    }
    update();
}

QPoint ChaserEnemy::calculateTargetTile(const Player* player) const {
    return player->gridPos();
}

QPoint AmbusherEnemy::calculateTargetTile(const Player* player) const {
    QPoint pPos = player->gridPos();
    QPointF dir = directionVector(player->currentDirection());
    return QPoint(pPos.x() + static_cast<int>(dir.x() * 4),
                  pPos.y() + static_cast<int>(dir.y() * 4));
}

QPoint PatrolEnemy::calculateTargetTile(const Player* player) const {
    QPoint pPos = player->gridPos();
    QPoint myPos = gridPos();
    double dist = std::hypot(pPos.x() - myPos.x(), pPos.y() - myPos.y());
    if (dist < 6.0) {
        return pPos;
    }
    return QPoint(1, Config::ROWS - 2);
}

QPoint RandomEnemy::calculateTargetTile(const Player*) const {
    int randCol = QRandomGenerator::global()->bounded(Config::COLS);
    int randRow = QRandomGenerator::global()->bounded(Config::ROWS);
    return QPoint(randCol, randRow);
}
