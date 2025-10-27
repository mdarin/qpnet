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

#include "transitions.h"
#include "arc.h"
#include "document.h"
#include "StatisticsModel.h"

Transition::Transition(Document *d, QString name, QPointF pos)
: Object(d), prio(0), distr_type(Distribution::normal), distr(0), needNewDelay(true), isHoldingTokens(false)
, delayLeft(0)// только что созданный переход требует обновления на следующем такие
{
	setDistr(Distribution::none);
	distr->setProperty("value", 0);
	setName(name);
	setPos(pos);
	setFlag(QGraphicsItem::ItemIsSelectable);
	setFlag(QGraphicsItem::ItemIsMovable);
}
Transition::~Transition()
{
	foreach (Arc* a, in_arc)
		delete a;
	foreach (Arc* a, out_arc)
		delete a;
}

bool Transition::executeHolding()
{
	bool justReleased = false;
	bool isHoldingTokensTmp = isHoldingTokens;//	чтобы не изменять отображение во время работы метода
	if (!isHoldingTokensTmp) //если переход еще не взял фишки
	{
		//то проверяем, может ли он это сделать
		if (checkInArcs() && checkOutArcs())
		{
			//берем фишки
			executeInArcs();
			isHoldingTokensTmp = true;
		}
		else delayLeft = -1;
	}
	//если подошло время срабатывания
	if (isHoldingTokensTmp && updateDelay())
	{
		//отдаём фишки
		executeOutArcs();
		if(m_reportStatistics) document->statisticsModel()->reportTransition(this);
		isHoldingTokensTmp = false;
		justReleased = true;
		needNewDelay = true;
	}
	isHoldingTokens = isHoldingTokensTmp;
	return isHoldingTokens || justReleased;// true, если переход держит фишки или только что выпустил их
}

bool Transition::executeNonHolding()
{
	if(checkInArcs() && checkOutArcs())
	{
		if(updateDelay())
		{
			executeInArcs();
			executeOutArcs();
			if(m_reportStatistics) document->statisticsModel()->reportTransition(this);
			needNewDelay = true;
		}
		return true;
	}
	else
	{
		needNewDelay = true;
		delayLeft = -1;
		return false;
	}
}

bool Transition::updateDelay()
{
	if (needNewDelay) //нужно ли получить новое число задержки
	{
		delayLeft = distr->execute();
		needNewDelay = false;
	}
	if(delayLeft == 0) return true;
	else
	{
		--delayLeft;
		return false;
	}
}

//////////////////////////////////////////////////////////////////////////
// для режима пропуска пустых шагов
int Transition::stepsToPassBeforeExecute() const
{
	return delayLeft;
}

void Transition::passSteps(int steps)
{
	if(delayLeft != -1)
	{
		delayLeft -= steps;
		Q_ASSERT(delayLeft >= 0);
	}
}
//////////////////////////////////////////////////////////////////////////

void Transition::setPrio(int v)
{
	emit changed();
	prio = v;
}
void Transition::setDistr(Distribution::Type t)
{
	if (t != distr_type)
	{
		delete distr;
		distr = Distribution::create(t, this);
		distr_type = t;
		needNewDelay = true;
		connect(distr, SIGNAL(changed()), SIGNAL(changed()));
	}
	emit changed();
}
bool Transition::connectOutArc(Arc* arc)
{
	if (arc->transition == this)
		return false;
	out_arc.append(arc);
	arc->transition = this;
	arc->update();
	connect(arc, SIGNAL(changed()), SIGNAL(changed()));
	emit changed();
	return true;
}
bool Transition::connectInArc(Arc* arc)
{
	if (arc->transition == this)
		return false;
	in_arc.append(arc);
	arc->transition = this;
	arc->update();
	emit changed();
	return true;
}
void Transition::disconnectOutArc(Arc* arc)
{
	out_arc.removeAll(arc);
	emit changed();
}
void Transition::disconnectInArc(Arc* arc)
{
	in_arc.removeAll(arc);
	emit changed();
}
void Transition::reset()
{
	isHoldingTokens = 0;
	needNewDelay = true;
	delayLeft = 0;
}
QRectF Transition::boundingRect() const
{
	return brect;
}
void Transition::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
	painter->setBrush(QBrush(Qt::white));
			
	QRectF rect(-8.5, -24.5, 16, 48);
	QRectF t = rect | drawName(painter);
	t.adjust(-5,-5,5,5);
	if (t != brect)
	{
		prepareGeometryChange();
		brect = t;
		update();	
	}
	//painter->setPen(QPen(Qt::black,0));
	//painter->drawRect(boundingRect());
	painter->drawRect(rect);
	//drawName(painter);
	if (isHoldingTokens)
	{
		painter->setPen(Qt::black);
		painter->setBrush(Qt::black);
		painter->drawEllipse(-4,-4,8,8);
	}
	if (isSelected())
	{
		painter->setPen(Qt::NoPen);
		painter->setBrush(QColor(0,0,255,100));
		painter->drawRect(rect);
	}
}
QPainterPath Transition::shape() const
{
	QPainterPath path;
	path.addRect(-8, -24, 16, 48);
	return path;
}

bool Transition::checkInArcs()
{
	register int c = in_arc.count();
	//проверка входящих дуг
	for (int i = 0; i < c; i++)
	{
		if (!static_cast<ArcPT*>(in_arc[i])->check())
		{
			return false;
		}
	}
	return true;
}

bool Transition::checkOutArcs()
{
	register int c = out_arc.count();
	for (int i = 0; i < c; i++)
	{
		if (!static_cast<ArcTP*>(out_arc[i])->check())
		{
			return false;
		}
	}
	return true;
}

void Transition::executeInArcs()
{
	register int c = in_arc.count();
	for (int i = 0; i < c; i++)
	{
		static_cast<ArcPT*>(in_arc[i])->execute();
	}
}

void Transition::executeOutArcs()
{
	register int c = out_arc.count();
	for (int i = 0; i < c; i++)
	{
		static_cast<ArcTP*>(out_arc[i])->execute();
	}
}


bool TransitionLessThan(const Transition* t1, const Transition* t2)
{
	return t1->getPrio()>t2->getPrio();
}
