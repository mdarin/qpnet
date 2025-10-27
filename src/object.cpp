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
#include "object.h"
#include "arc.h"
#include "document.h"
#include <QPainter>

Object::Object(Document * d)
{
	setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);//чтобы 	вызывался itemChange пори изменении объекта

	document = d;
	connect(this, SIGNAL(changed()), d, SLOT(modification()));
}
void Object::setName(QString n)
{
	name = n;
	emit changed();
}

QString Object::getName() const
{
	return name;
}
QVariant Object::itemChange(GraphicsItemChange change, const QVariant &value)
{
	if (change == QGraphicsItem::ItemPositionChange)
	{
		emit changed();
		QPointF point = value.toPointF(); 
		point.setX((int)(point.x()/25+0.5)*25);
		point.setY((int)(point.y()/25+0.5)*25);
		//value. = point;
		foreach (Arc * arc, in_arc)
		{
			arc->update();
		}
		foreach (Arc * arc, out_arc)
		{
			arc->update();
		}
		return point;
	}
	return value;
}
QRectF Object::drawName(QPainter *painter)
{
	if (getName().isEmpty())
		return QRectF();
	painter->save();
	QRectF nameRect = painter->boundingRect(QRectF(0,0,0,0), Qt::AlignCenter | Qt::AlignHCenter, getName());
	nameRect.adjust(-2,-2,2,2);
	nameRect.moveTop(26);
	painter->setPen(Qt::NoPen);
	if (isSelected())
		painter->setBrush(QBrush(QColor(0,0,255,100)));
	else
		painter->setBrush(QColor(220,220,220,200));
	painter->drawRoundRect(nameRect, 50,50);
	painter->setPen(QPen(Qt::black));
	painter->drawText(nameRect, Qt::AlignCenter | Qt::AlignHCenter,getName());
	painter->restore();
	return nameRect;
}
