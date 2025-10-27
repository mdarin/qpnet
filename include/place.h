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
#ifndef PLACE_H_
#define PLACE_H_

#include "object.h"
#include "random.h"

class QSvgRenderer;
class QPixmap;
class QIcon;

class Place : public Object
{
	Q_OBJECT
	Q_PROPERTY(int value READ getSValue WRITE setSValue USER true)
public:
	Place(Document *,QString, QPointF);
	~Place();
	
	inline int getValue() const { return value; }
	inline int getSValue() const { return svalue; }
	void setValue(int);
	void setSValue(int);

	//внести изменения
	bool commit();
	
	bool connectInArc(Arc* arc);
	bool connectOutArc(Arc* arc);
	void disconnectInArc(Arc* arc);
	void disconnectOutArc(Arc* arc);
	
	void setIcon(QIcon*);
	QRectF boundingRect() const;
	void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);
	QPainterPath shape() const;
	
	void reset();
	
	//положительное изменение
	int dp;
	//отрицательное изменение
	int dn;
protected:
	int value;
	//стартовое число фишек
	int svalue;
	QIcon* icon;
private:
	QRectF brect;
};

Q_DECLARE_METATYPE(const Place*);

#endif /*PLACE_H_*/
