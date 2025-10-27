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

#include <QPainter>
#include <QIcon>
#include <QFontMetrics>
#include <QStyleOptionGraphicsItem>

#include "place.h"
#include "arc.h"
#include "document.h"
#include "StatisticsModel.h"

Place::Place(Document *d, QString name, QPointF pos)
: Object(d), dp(0), dn(0), value(0), svalue(0), icon(0)
{
	//icon = new QIcon(QString(":images/svg/face-angel.svg"));
	//svg->load(QString(":images/svg/smiley.svg"));
	setName(name);
	setPos(pos);
	setFlag(QGraphicsItem::ItemIsSelectable);
	setFlag(QGraphicsItem::ItemIsMovable);
	brect = QRectF(-24,-24,48,64);
}
Place::~Place()
{
	foreach (Arc* a, in_arc)
		delete a;
	foreach (Arc* a, out_arc)
		delete a;
}
bool Place::connectInArc(Arc* arc)
{
	if (arc->place == this)
		return false;
	in_arc.append(arc);
	arc->place = this;
	arc->update();
	emit changed();
	return true;
}
bool Place::connectOutArc(Arc* arc)
{
	if (arc->place == this)
		return false;
	out_arc.append(arc);
	arc->place = this;
	arc->update();
	connect(arc, SIGNAL(changed()), SIGNAL(changed()));
	emit changed();
	return true;
}
void Place::disconnectInArc(Arc* arc)
{
	in_arc.removeAll(arc);
	emit changed();
}
void Place::disconnectOutArc(Arc* arc)
{
	out_arc.removeAll(arc);
	emit changed();
}
void Place::setIcon(QIcon* i)
{
	if (i)
		icon = i;	
}
//TODO: увеличивать, прямоугольник, если в него не влезает текст
QRectF Place::boundingRect() const
{
	return brect;
}
void Place::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
	QRectF rect(-24,-24,48,48);
	if (icon)
	{
		painter->drawPixmap(rect.toRect(),icon->pixmap(painter->worldMatrix().mapRect(rect).toRect().size()));
	}
	else
	{
		painter->setBrush(QBrush(Qt::white));
		painter->setPen(QPen(Qt::black));
		painter->drawEllipse(rect);
		if (isSelected())
		{
			painter->setPen(Qt::NoPen);
			painter->setBrush(QColor(0,0,255,100));
			painter->drawEllipse(rect);
		}
	}
	
	painter->setPen(Qt::black);
	QString svalue;
	svalue.setNum(getValue());
	//QRectF textRect(option->fontMetrics.boundingRect(svalue));
	QRectF textRect = painter->boundingRect(QRectF(0,0,0,0), Qt::AlignCenter | Qt::AlignHCenter, svalue);
//	textRect.moveCenter(QPointF(0,0));
	textRect.adjust(-2,-2,2,2);
	QRectF t = textRect | rect | drawName(painter);
	t.adjust(-5,-5,5,5);
	if (t != brect)
	{
		prepareGeometryChange();
		brect = t;
		update();	
	}
	painter->setPen(QPen(Qt::NoPen));
	painter->setBrush(QColor(220,220,220,200));
	//painter->drawEllipse(-24, -24, 48, 48);
	painter->drawRoundRect(textRect, 50,50);
	painter->setPen(QPen(Qt::black));
	painter->drawText(textRect, Qt::AlignCenter | Qt::AlignHCenter,svalue);
}

QPainterPath Place::shape() const
{
	//qDebug("Place::shape()");
	QPainterPath path;
	path.addEllipse(-24, -24, 48, 48);
	return path;
}

void Place::setValue(int value)
{
	this->value = value;
}
void Place::setSValue(int value)
{
	emit changed();
	svalue = value;
	this->value = value;
}
void Place::reset()
{
	value = svalue;
}

bool Place::commit()
{
	if (dp || dn)
	{
		setValue(value+dp-dn);
		if(m_reportStatistics) document->statisticsModel()->reportPlace(this);
		dp = dn = 0;
		return true;
	}
	return false;
}
