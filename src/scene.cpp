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
#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>
#include <QDebug>
#include <QPainter>
#include <QImage>
#include <QPaintDevice>
#include "scene.h"
#include "object.h"
#include "place.h"
#include "transitions.h"
#include "arc.h"

Scene::Scene() : mode(selectAndMove), arc(0), selecting(false), m_isEditable(true)
{
	//mode = MainWindow::selectAndMove;
	selection_rect.setVisible(false);
	selection_rect.setZValue(10);
	selection_rect.setPen(QPen(Qt::blue));
	selection_rect.setBrush(QBrush(QColor(0,0,255,100)));
	addItem(&selection_rect);
	redraw_timer.setInterval(50);
	redraw_timer.start();
	connect(&redraw_timer, SIGNAL(timeout()), this, SLOT(update()));
}
Scene::~Scene()
{
	if (arc)
		delete arc;
}
void Scene::setMode(Mode m)
{
	mode = m;
	if (arc)
	{
		removeItem(arc);
		delete arc;
		arc = 0;
	}
}

//* Qt4 -> Qt5
// В Qt5 он изменился и теперь требует второй аргумент — трансформацию устройства:
// 💡 QTransform() — это единичная (identity) трансформация, что эквивалентно поведению Qt4. 

void Scene::mousePressEvent(QGraphicsSceneMouseEvent * mouseEvent)
{
	if(mode == selectAndMove)
	{//если выбрана стрелка
		if(mouseEvent->button() == Qt::LeftButton)
		{
			if (!itemAt(mouseEvent->scenePos(), views().first()->transform()))
			{
				selecting = true;
				start_selection = mouseEvent->scenePos();
				return;
			}
			QGraphicsScene::mousePressEvent(mouseEvent);
		}

	}
	else if(m_isEditable)
	{//для всех остальных инструментов обработка только если разрешено редактирование
		switch (mode)
		{
			case insertPlace:
				if (mouseEvent->button() == Qt::LeftButton)
					emit placeInsert(mouseEvent->scenePos());
				break;
			case insertTransition:
				if (mouseEvent->button() == Qt::LeftButton)
					emit transitionInsert(mouseEvent->scenePos());
				break;
			case connecting:
				if (!arc)
				{
					Object* obj = dynamic_cast<Object*>(itemAt(mouseEvent->scenePos(), views().first()->transform()));
					if (!obj)
						break;
					if (dynamic_cast<Place*>(obj))
					{
						arc = new ArcPT();
					}
					else if (dynamic_cast<Transition*>(obj))
					{
						arc = new ArcTP();
					}
					obj->connectOutArc(arc);
					addItem(arc);
					arc->setPos(mouseEvent->scenePos());
					arc->from = arc->mapFromScene(mouseEvent->scenePos());
					arc->to = arc->mapFromScene(mouseEvent->scenePos());
				}
				else
				{
					if (mouseEvent->button() == Qt::RightButton)
					{
						removeItem(arc);
						delete arc;
						arc = 0;
						return;
					}
					Object* obj = dynamic_cast<Object*>(itemAt(mouseEvent->scenePos(), views().first()->transform()));
					if (!obj)
					{
						arc->setPos(mouseEvent->scenePos());
						arc->to = QPointF(0,0);
						arc->pointset = true;
						arc->update();
						break;
					}
					//Если выделенный объект типа Place и дуга типа ArcToPlace
					//или объект типа Transition и дуга ArcToTransition
					if ((dynamic_cast<Place*>(obj) && dynamic_cast<ArcTP*>(arc)) ||
						(dynamic_cast<Transition*>(obj) && dynamic_cast<ArcPT*>(arc)))
					{
						//то мы можем их соеденить
						obj->connectInArc(arc);
						//arc->update();
						if (!arc->pointset)
						{
							arc->setPos(arc->mapToScene(QPointF((arc->from.x()-arc->to.x())/2+arc->to.x(),(arc->from.y()-arc->to.y())/2+arc->to.y())));
							arc->pointset = true;
						}
						arc->updateRect();
						arc = 0;
					}
				}
				break;
		}
	}
}
void Scene::mouseReleaseEvent(QGraphicsSceneMouseEvent * mouseEvent)
{
	if (selecting)
	{
		selecting = false;
		selection_rect.setVisible(false);
		if (start_selection != mouseEvent->scenePos())
		{
			QPainterPath path;
			path.addRect(QRectF(start_selection, mouseEvent->scenePos()).normalized());
			setSelectionArea(path);
			return;
		}
		clearSelection();
		return;
	}
	if (mouseEvent->button() == Qt::LeftButton)
		QGraphicsScene::mouseReleaseEvent(mouseEvent);
}
void Scene::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
	if(mode == selectAndMove)
	{//если инструмент - стерлка
		if (mouseEvent->buttons() | Qt::LeftButton)
		{
			if (selecting)
			{
				selection_rect.setRect(QRectF(start_selection, mouseEvent->scenePos()).normalized());
				if (!selection_rect.isVisible())
					selection_rect.setVisible(true);
			}
			QGraphicsScene::mouseMoveEvent(mouseEvent);
		}
	}
	else if(m_isEditable)
	{//иначе только если в режиме редактирования
		if (mode == connecting)
		{
			if (arc)
			{
				arc->to = arc->mapFromScene(mouseEvent->scenePos());
				arc->updateRect();
				arc->update();
			}
			return;
		}
	}
}
void Scene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * mouseEvent)
{
	mousePressEvent(mouseEvent);
}

void Scene::drawBackground(QPainter * painter, const QRectF & rect)
{
	if (!dynamic_cast<QImage*>(painter->device()))
	{
		int gridStep = 25;
		painter->save();
		painter->setRenderHint(QPainter::Antialiasing, false);
		painter->setPen(QColor(240,240,255));
		int t = (int)rect.bottom()/gridStep;
		for (int i = (int)rect.top()/gridStep; i <= t; i++)
		{
			painter->drawLine((int)rect.left(),i*gridStep,(int)rect.right(),i*gridStep);
		}
		t = (int)rect.right()/gridStep;
		for (int i = (int)rect.left()/gridStep; i <= t; i++)
		{
			painter->drawLine(i*gridStep,(int)rect.top(),i*gridStep,(int)rect.bottom());
		}
		painter->restore();
	}
}

void Scene::setEditable(bool editable)
{
	m_isEditable = editable;
}

bool Scene::isEditable() const
{
	return m_isEditable;
}

void Scene::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
	QGraphicsItem* item = itemAt(event->scenePos(),  views().first()->transform());
	if(item)
	{
		if(Place* p = dynamic_cast<Place*>(item))
		{
			emit placeContextMenu(p);
		}
		else if(Transition* t = dynamic_cast<Transition*>(item))
		{
			emit transitionContextMenu(t);
		}
	}
}
