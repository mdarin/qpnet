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
#ifndef OBJECT_H_
#define OBJECT_H_
#include <QGraphicsItem>
#include <QObject>
#include <QList>
#include <QLinkedList>
class Arc;
class Document;

class Object : public QObject, public QGraphicsItem
{
	Q_OBJECT
	Q_PROPERTY(QString name READ getName WRITE setName USER true)
	friend class MainWindow;
	friend class Document;
public:
	Object(Document *);
	void setName(QString);
	QString getName() const;
	//соединение с входящей дугой
	virtual bool connectInArc(Arc* arc) = 0;
	//соединение с исходящей дугой
	virtual bool connectOutArc(Arc* arc) = 0;
	//отсоединение входящей дуги
	virtual void disconnectInArc(Arc* arc) = 0;
	//отсоединение исходящий дуги
	virtual void disconnectOutArc(Arc* arc) = 0;
	virtual void reset() = 0;
	
	void setReportStatisticsFlag(bool on) const {m_reportStatistics = on;}
protected:
	QVariant itemChange(GraphicsItemChange change, const QVariant &value);
	QList<Arc*> in_arc;
	QList<Arc*> out_arc;
	QRectF drawName(QPainter *);
	Document *document;

	mutable bool m_reportStatistics;
private:
	QString name;
	QRectF nameRect;
signals:
	void changed();
};

Q_DECLARE_METATYPE(const Object*);

#endif /*OBJECT_H_*/
