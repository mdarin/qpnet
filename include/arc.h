/*
  Copyright (C) 2007 Kochetkov Nikita <swappp at gmail dot com>

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/
#ifndef ARC_H_
#define ARC_H_
#include <QGraphicsItem>
#include "place.h"
#include "random.h"

//class Place;
class Transition;
class Object;
class Scene;

class Arc : public QObject, public QGraphicsItem
{
	Q_OBJECT
	Q_PROPERTY(int block READ getBlock WRITE setBlock USER true)
	Q_ENUMS(BlockType)
	Q_PROPERTY(BlockType block_type READ getBlockType WRITE setBlockType USER true)
	Q_PROPERTY(Distribution::Type distr READ getDistr WRITE setDistr USER true)
	Q_PROPERTY(QObject* distr_options READ getDistrO USER true)
	friend class Place;
	friend class Transition;
	friend class Scene;
	friend class Document;
	friend class MainWindow;
public:
	enum BlockType {none, gt, lt};
	Arc();
	virtual ~Arc();

	Distribution::Type getDistr()
	{return distr_type;}
	virtual void setDistr(Distribution::Type);
	QObject* getDistrO()
	{return distr;}

	void setBlock(int value);
	void setBlockType(BlockType);
	inline int getBlock()
	{return block;}
	inline BlockType getBlockType()
	{return bt;}
	virtual void reset() = 0;
	
	void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);
	QRectF boundingRect() const;
//	void updatePosition();
	virtual Object* getFrom() = 0;
	virtual Object* getTo() = 0;
	QPainterPath shape() const;
protected:
	Place* place;
	Transition* transition;

	virtual QPen getPen() = 0;
	void updateRect();
	QVariant itemChange(GraphicsItemChange change, const QVariant &value);
//	void mousePressEvent(QGraphicsSceneMouseEvent * event);
	
	QPointF from;
	QPointF to;
	QRectF rect;
//	Place* place;
//	Transition* transition;
	//QPointF point;
	bool pointset;
	//QLinkedList<QPointF> path;
	Distribution* distr;
	Distribution::Type distr_type;
private:
	int block;
	BlockType bt;
signals:
	void changed();
};

//Дуга от места к переходу
class ArcPT : public Arc
{
	Q_OBJECT
public:
	ArcPT();
	~ArcPT();
	
	void setDistr(Distribution::Type);
	//ArcToPlace(Transitions, Place);
	Object* getFrom();
	Object* getTo();
	//Проверка, может ли место отдать фишки
	bool check();
	void execute();
	void reset();
protected:
	//число фишек, которое следует взять
	int rvalue;
	//надо ли обновлять это число
	bool rvalue_n;
	QPen getPen();
};

//Дуга от перехода к месту
class ArcTP : public Arc
{
	Q_OBJECT
public:
	~ArcTP();
	//ArcToTransitions(Place, Transitions);
	Object* getFrom();
	Object* getTo();
	//Проверка, может ли место принять фишки
	bool check();
	void execute();
	void reset(){}
protected:
	QPen getPen();
};
#endif /*ARC_H_*/
