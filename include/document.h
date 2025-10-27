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
#ifndef DOCUMENT_H_
#define DOCUMENT_H_
#include <QString>
#include <QVector>
#include <QObject>
#include <QPointF>

class Place;
class Transition;
class QDomElement;
class QDomDocument;
class QGraphicsItem;
class Scene;
class StatisticsModel;

class Document : public QObject
{
	Q_OBJECT
public:
	static const int FORMAT_VERSION_MAJOR = 1;//Версия формата приложения
	static const int FORMAT_VERSION_MINOR = 2;

	Document();
	void setScene(Scene* s);
	bool load(QString);
	bool save(QString file_name);

	void append(QDomElement *, bool selected = false, QPoint pos = QPoint());
	QString getXML(QList<QGraphicsItem *>);
	QString cur_file;
	bool is_untitled;
	void deleteItems(QList<QGraphicsItem *>);
	QVector<Place*> places;
	QVector<Transition*> transitions;
	//сборсить состояние сети в исходное
	void reset();
	bool modificated();
	void formatVersion(int& major, int& minor);///< Версия формата открытого документа
	//глобальные настройки
	bool areTransitionsNonHolding() const;	///< Захватывают ли переходы фишки. @todo если будут ещё настройки - сделать для них отдельную структуру.
	void setTransitionsNonHolding(bool set);	///< Задать режим захвата фишек

	//статистика
	void setStatisticsModel(StatisticsModel* model) {m_statisticsModel = model;}
	StatisticsModel* statisticsModel() const {return m_statisticsModel;}
public slots:
	void modification();
	void placeInsert(QPointF pos);
	void transitionInsert(QPointF pos);
private:
	//вспомогательные методы чтения
	bool readFormatVersion(const QDomElement& root);
	bool readGlobalOptions(const QDomElement& root);
	bool readObjects(const QDomElement& root);
	void loadObjectAttr(QObject*, QDomElement*);
	//вспомогательные функции записи
	void writeObjects(QDomDocument& doc) const;
	void writeGlobalOptions(QDomDocument& doc) const;
	void writeFormatVersion(QDomDocument& doc) const;
	void saveObjectAttr(QObject* obj, QDomElement* element) const;

	bool mod;
	Scene *scene;
	int place_n;
	int transition_n;
	
	//глобальные настройки
	struct 
	{
		int major, minor;
	}m_fromatVersion;
	bool m_areTransitionsNonHolding;

	//статистика
	StatisticsModel* m_statisticsModel;
};
#endif /*DOCUMENT_H_*/
