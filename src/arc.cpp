/*
  Copyright (C) 2008 Kochetkov Nikita <swappp at gmail dot com>
                     Shestakov Boris <melifaro_exo at rambler dot ru>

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
#include <QPen>
#include <QPainter>
#include <cmath>
#include "arc.h"
#include "place.h"
#include "transitions.h"

Arc::Arc() : place(0), transition(0), pointset(false), distr(0), distr_type(Distribution::uniform), block(0), bt(none) 
{
	setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);//чтобы 	вызывался itemChange пори изменении дуги

	setDistr(Distribution::none);
	setZValue(-1);
	setFlag(QGraphicsItem::ItemIsSelectable);
	setFlag(QGraphicsItem::ItemIsMovable);
}
Arc::~Arc()
{}

void Arc::setDistr(Distribution::Type t)
{
	if (t != distr_type)
	{
		delete distr;
		distr = Distribution::create(t, this);
		distr_type = t;
		connect(distr, SIGNAL(changed()), SIGNAL(changed()));
	}
	emit changed();
}

void Arc::setBlock(int value)
{
	block = value;
	emit changed();
}
void Arc::setBlockType(BlockType t)
{
	bt = t;
	emit changed();
}
void Arc::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
	updateRect();
//	if (isSelected())
//	{
//		painter->setPen(Qt::blue);
//		painter->drawPath(shape());
//	}
	QPen p = getPen();
	if (bt != none)
		p.setColor(Qt::red);
	painter->setPen(p);
	if (pointset)
	{
		/*QPainterPath path;
		path.moveTo(from);
		path.lineTo(QPointF(0,0));
		path.lineTo(QPointF(0.001,from.y()+0.001));
		//painter->drawPath(path.subtracted(mapFromItem(getFrom(),getFrom()->shape())));
		painter->drawLine(path.subtracted(mapFromItem(getFrom(),getFrom()->shape())).pointAtPercent(0), QPointF(0,0));*/
		if (getTo())
		{
			QPainterPath path;
			path.moveTo(to);
			path.lineTo(QPointF(0,0));
			path.lineTo(QPointF(0.001,to.y()+0.001));
			//painter->drawPath(path.subtracted(mapFromItem(getTo(),getTo()->shape())));
			QLineF line(QPointF(0,0),path.subtracted(mapFromItem(getTo(),getTo()->shape())).pointAtPercent(0));
			const qreal Pi = 3.14;
			double angle = line.angle()/180*Pi-Pi;//std::acos(line.dx()/line.length());
			/*if (line.dy() >= 0)
				angle = (Pi * 2) - angle;*/
			QPolygonF arrow;
			painter->save();
			arrow<<line.p2()<<(line.p2() + QPointF(std::sin(angle + Pi / 2.8) * 10, std::cos(angle + Pi / 2.8) * 10))<<(line.p2() + QPointF(std::sin(angle + Pi - Pi / 2.8) * 10, std::cos(angle + Pi - Pi / 2.8) * 10));
			painter->setPen(Qt::NoPen);
			painter->setBrush(p.color());
			painter->drawPolygon(arrow);
			painter->restore();
			line.setLength(line.length()-5);
			painter->drawLine(line);
			//painter->drawLine(line.p1(), line.p1() + QPointF(sin(angle + Pi / 3) * 10, cos(angle + Pi / 3) * 10));
			//painter->drawLine(line.p1(), line.p1() + QPointF(sin(angle + Pi - Pi / 3) * 10, cos(angle + Pi - Pi / 3) * 10));
			/*QPointF endPoint(path.subtracted(mapFromItem(getTo(),getTo()->shape())).pointAtPercent(0));
			painter->drawLine(QPointF(0,0),endPoint);
			double pi=3.14; 
			double fi1 = std::acos(endPoint.x()/sqrt(endPoint.x()*endPoint.x()+endPoint.y()*endPoint.y())); 
			double fi = fi1+pi; 
			QPointF leftPoint(30*std::cos(fi+pi/6)+endPoint.x(),30*std::sin(fi+pi/6)+endPoint.y());
			QPointF rightPoint(30*std::cos(endPoint.x()-pi/6)+endPoint.x(),30*std::sin(fi-pi/6)+endPoint.y()); 
			painter->drawLine(endPoint, leftPoint); 
			painter->drawLine(endPoint, rightPoint);*/
		}
		else
			painter->drawLine(to, QPointF(0,0));
		//painter->drawPath(path);
		
		//painter->drawLine(path.pointAtPercent(1), QPointF(0,0));
		painter->drawLine(from, QPointF(0,0));
		//painter->drawLine(to, QPointF(0,0));
		QRectF el(-5,-5,10,10);
		//el.moveCenter(point);
		if (bt == none)
			painter->setBrush(Qt::black);
		else
			painter->setBrush(Qt::red);
		painter->setPen(Qt::NoPen);
		if (isSelected())
		{
			painter->setBrush(QColor(100,100,200));
		}
		painter->drawEllipse(el);
	}
	else
	{
		painter->drawLine(from, to);
	}
	
	//qDebug("Arc::paint(); point1(%f,%f) point2(%f,%f)",from.x(),from.y(),to.x(),to.y());
}
QPainterPath Arc::shape() const
{
	if (pointset)
	{
		QRectF el(-5,-5,10,10);
		//el.moveCenter(point);
		QPainterPath path;
		path.addRect(el);
		return path;
	}
	return QGraphicsItem::shape();
}

QRectF Arc::boundingRect() const
{
	return rect;
}

void Arc::updateRect()
{
	
	if (getFrom())
		from = mapFromItem(getFrom(), 0, 0);
	if (getTo())
		to = mapFromItem(getTo(), 0, 0);
	qreal min_x = from.x(), min_y = from.y(), max_x = from.x(), max_y = from.y();
	if (0 < min_x)
		min_x = 0;
	if (0 > max_x)
		max_x = 0;
	if (0 < min_y)
		min_y = 0;
	if (0 > max_y)
		max_y = 0;
	if (to.x() < min_x)
		min_x = to.x();
	if (to.x() > max_x)
		max_x = to.x();
	if (to.y() < min_y)
		min_y = to.y();
	if (to.y() > max_y)
		max_y = to.y();
	QRectF nrect = QRectF(min_x, min_y, max_x-min_x, max_y-min_y).adjusted(-5,-5,5,5);
	if (rect != nrect)
	{
		prepareGeometryChange();
		//update();//возможно в какой нибудь из следующих версий Qt это не понадобится :)
		rect = nrect;
		update();
	}
}
//void Arc::mousePressEvent(QGraphicsSceneMouseEvent * event)
//{
//	qDebug("Arc::mousePressEvent()");
//	QGraphicsItem::mousePressEvent(event);
//}
QVariant Arc::itemChange(GraphicsItemChange change, const QVariant &value)
{
	if (change == QGraphicsItem::ItemPositionChange)
	{
		QPointF point = value.toPointF(); 
		point.setX((int)(point.x()/25+0.5)*25);
		point.setY((int)(point.y()/25+0.5)*25);
		emit changed();
		return point;
	}
	return QGraphicsItem::itemChange(change, value);
}
ArcPT::ArcPT() : rvalue_n(true)
{}
ArcPT::~ArcPT()
{
	Object* o;
	if (o = place)
	{
		place = 0;
		o->disconnectOutArc(this);
	}
	if (o = transition)
	{
		transition = 0;
		o->disconnectInArc(this);
	}
}
void ArcPT::setDistr(Distribution::Type t)
{
	Arc::setDistr(t);
	rvalue_n = true;
}
bool ArcPT::check()
{
	if (rvalue_n)
	{
		rvalue = distr->execute();
		rvalue_n = false;	
	}
	return place->getValue() - place->dn >= rvalue &&
		(
			getBlockType() == none ||
			(
				(getBlockType() == lt && place->getValue() < getBlock())
			||
				(getBlockType() == gt && place->getValue() > getBlock())
			)
		);
}

void ArcPT::execute()
{
	if (rvalue_n)
		rvalue = distr->execute();	
	place->dn += rvalue;
	rvalue_n = true;
}
QPen ArcPT::getPen()
{
	return QPen(Qt::black);
}
Object* ArcPT::getFrom()
{
	return place;
}

Object* ArcPT::getTo()
{
	return transition;	
}
void ArcPT::reset()
{
	rvalue_n = true;
}
ArcTP::~ArcTP()
{
	Object* o;
	if (o = transition)
	{
		transition = 0;
		o->disconnectOutArc(this);
	}
	if (o = place)
	{
		place = 0;
		o->disconnectInArc(this);
	}
}
bool ArcTP::check()
{
	return getBlockType() == none ||
		(
			(getBlockType() == lt && place->getValue() < getBlock())
		||
			(getBlockType() == gt && place->getValue() > getBlock())
		);
}
void ArcTP::execute()
{
	place->dp += distr->execute();
}
QPen ArcTP::getPen()
{
	QPen pen(Qt::black);
	QVector<qreal> dashes;
	dashes << 8 << 4;
	pen.setDashPattern(dashes);
	return pen;
}
Object* ArcTP::getFrom()
{
	return transition;
}
Object* ArcTP::getTo()
{
	return place;	
}
