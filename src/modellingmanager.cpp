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

#include <QTimer>

#include "modellingmanager.h"
#include "document.h"
#include "place.h"
#include "transitions.h"
#include "StatisticsModel.h"

ModellingManager::ModellingManager()
: m_isIdleSkipOn(false)
, m_curStep(0)
{
	slowRunTimer = new QTimer(this);
	slowRunTimer->setInterval(1000);
	connect(slowRunTimer, SIGNAL(timeout()), SLOT(step()));

	m_thread.setManager(this);
}
ModellingManager::~ModellingManager()
{
}
void ModellingManager::setDocument(Document* d)
{
	doc = d;
}

void ModellingManager::run()
{
	m_thread.start();
}
void ModellingManager::stop()
{
	slowRunTimer->stop();
	m_thread.stop();
	m_thread.wait();
}

void ModellingManager::setRunSpeed(int speed)
{
	slowRunTimer->setInterval(1000/speed);
}
void ModellingManager::slowRun()
{
	slowRunTimer->start();	
}
bool ModellingManager::step()
{
	bool work = doStep();
	if( !work )//если модель остановилась
	{
		slowRunTimer->stop();
		emit stoped();
	}
	return work;
}

void placeCommiter(Place* p)
{
	p->commit();
}

int ModellingManager::doStepIdleSkip()
{
	//найдём число тактов, которое можно пропустить
	int stepsToPass = INT_MAX;
	register int c = doc->transitions.count();// видимо потому, что QList::count пересчитывает элементы при каждом вызове.
	for (int i = 0; i < c; i++)
	{
		Transition* const tr = doc->transitions.at(i);
		if(tr->stepsToPassBeforeExecute() >= 0 && tr->stepsToPassBeforeExecute() < stepsToPass) stepsToPass = tr->stepsToPassBeforeExecute();
	}

	//если хоть один переход будет выполнен
	if(stepsToPass < INT_MAX)
	{
		doc->statisticsModel()->passSteps(stepsToPass);
		for (int i = 0; i < c; i++)
		{//пропустим в каждом переходе stepsToPass тактов и выполним их
			Transition* const tr = doc->transitions.at(i);
			if(stepsToPass) tr->passSteps(stepsToPass);
			doc->areTransitionsNonHolding() ? tr->executeNonHolding() : tr->executeHolding();
		}

		std::for_each(doc->places.begin(), doc->places.end(), &placeCommiter);
		doc->statisticsModel()->endStep();
		m_curStep += stepsToPass+1;
		return stepsToPass;
	}
	return -1;
}

bool ModellingManager::doStep()
{
	bool work = false;
	register int c = doc->transitions.count();// видимо потому, что QList::count пересчитывает элементы при каждом вызове.
	for (int i = 0; i < c; i++)
	{
		Transition* const tr = doc->transitions.at(i);
		work |= doc->areTransitionsNonHolding() ? tr->executeNonHolding() : tr->executeHolding();
	}

	std::for_each(doc->places.begin(), doc->places.end(), &placeCommiter);
	doc->statisticsModel()->endStep();
	++m_curStep;
	return work;
}

void ModellingManager::reset()
{
	m_curStep = 0;
}


//////////////////////////////////////////////////////////////////////////
// class ModellingManager::runThread
//////////////////////////////////////////////////////////////////////////

ModellingManager::runThread::runThread() : r(false)/*, step_count(0), step_countResetFlag(false)*/
{
}

void ModellingManager::runThread::run()
{
	r = true;
	bool work;
	int stepsToPass;

	while (r)
	{
		if(manager->isIdleSkipOn())
		{
			stepsToPass = manager->doStepIdleSkip();
			work = (stepsToPass != -1);
		}
		else
		{
			work = manager->doStep();
		}

		if (!work) r = false; 
	}
	if (!work)
		emit manager->stoped();
	quit();
}

void ModellingManager::runThread::stop()
{
	r = false;
}
