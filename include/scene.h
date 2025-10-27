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
#ifndef SCENE_H_
#define SCENE_H_
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QTimer>
#include "mainwindow.h"
class Arc;

class Scene : public QGraphicsScene
{
	Q_OBJECT
public:
	enum Mode {selectAndMove, insertPlace, insertTransition, connecting};
	Scene();
	~Scene();
	void setMode(Mode m);

	/**	Задать режим редактирования сцены. 
	  *	При выключенном редактировании можно только выделять отдельные объекты	*/ 
	void setEditable(bool editable);
	bool isEditable() const;	///< Можно ли редактировать сцену
signals:
	void placeInsert(QPointF);
	void transitionInsert(QPointF);
	void deleteItems();

	void placeDoubleClick(Place*); ///< @todo убрать сие

	void placeContextMenu(Place*);
	void transitionContextMenu(Transition*);

protected:
	void mousePressEvent(QGraphicsSceneMouseEvent * mouseEvent);
	void mouseReleaseEvent(QGraphicsSceneMouseEvent * mouseEvent);
	void mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent);
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent * mouseEvent);
	//void keyPressEvent(QKeyEvent * keyEvent);
	void drawBackground(QPainter * painter, const QRectF & rect);

	virtual void contextMenuEvent(QGraphicsSceneContextMenuEvent *event);

private:
	//текущий режим (инструмент)
	Mode mode;
	//строющеяся дуга, может быть не 0 только в случае mode == connecting
	Arc *arc;
	//если true, значит сейчас происходит выделение облости
	bool selecting;
	//начальная точка выделения
	QPointF start_selection;
	//область выделения
	QGraphicsRectItem selection_rect;
	QTimer redraw_timer;

	bool m_isEditable;
};

#endif /*SCENE_H_*/
