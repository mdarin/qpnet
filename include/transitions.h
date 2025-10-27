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
#ifndef TRANSITIONS_H_
#define TRANSITIONS_H_
#include "object.h"
#include "random.h"

class Transition : public Object
{
	Q_OBJECT
	Q_PROPERTY(int priority READ getPrio WRITE setPrio USER true)
	Q_PROPERTY(Distribution::Type distr READ getDistr WRITE setDistr USER true)
	Q_PROPERTY(QObject* distr_options READ getDistrO USER true)
public:
	Transition(Document *, QString, QPointF);
	~Transition();
	
	int getPrio() const { return prio; }
	void setPrio(int);
	Distribution::Type getDistr() const { return distr_type; }
	void setDistr(Distribution::Type);
	QObject* getDistrO() const { return distr;}
	
	bool executeHolding();
	bool executeNonHolding();
	//для режима с пропуском пустых тактов
	void passSteps(int steps);///< пропустить steps тактов
	/**	Получить число шагов, на протяжении которых переход не будет изменять сеть.
	  *	@returns	0, если переход может изменить сеть на следующем шаге, 
	  *				-1, если не выполнены внешние условия срабатывания перехода,
	  *				иначе число шагов, в течение которых переход не будет менять сеть */
	int stepsToPassBeforeExecute() const;

	bool connectInArc(Arc* arc);
	bool connectOutArc(Arc* arc);
	void disconnectInArc(Arc* arc);
	void disconnectOutArc(Arc* arc);
	void reset();
	QRectF boundingRect() const;
	void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);
	QPainterPath shape() const;
private:
	/**	Обновляет число тактов, оставшихся до срабатывания.
	  *	@return true, если переходу пора сработать	*/
	bool updateDelay();
	bool needNewDelay;	///< требуется ли сгенерировать новое число задержки
	int delayLeft;	///< число тактов, оставшихся до срабатывания

	void executeOutArcs();
	void executeInArcs();
	bool checkOutArcs();
	bool checkInArcs();
	
	//приоритет перехода
	int prio;
	Distribution::Type distr_type;
	Distribution* distr;
	
	bool isHoldingTokens; ///< захватил ли переход фишки
	QRectF brect;
};
bool TransitionLessThan(const Transition* t1, const Transition* t2);

Q_DECLARE_METATYPE(const Transition*);

#endif /*TRANSITIONS_H_*/
