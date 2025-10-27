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
#include <QtXml>

#include "place.h"
#include "transitions.h"
#include "document.h"
#include "arc.h"
#include "scene.h"

#include "StatisticsModel.h"

Document::Document()
: is_untitled(true), mod(false), place_n(1), transition_n(1), m_areTransitionsNonHolding(false)
, m_statisticsModel(NULL)
{
	m_fromatVersion.major = -1;//недопустимая версия по умолчанию
	m_fromatVersion.minor = -1;
}
void Document::setScene(Scene *s)
{
	scene = s;	
}
bool Document::load(QString file_name)
{
	cur_file = file_name;
	is_untitled = false;
	
	QFile in(file_name);
	in.open(QIODevice::ReadOnly);
	QTextStream stream(&in);
	stream.setCodec("UTF-8");
	stream.setAutoDetectUnicode(true);
	QString xmlStr = stream.readAll();
	in.close();

	// Qt поддерживает только один корневой элемент XML. Версия 1.1 ожидает, что корневым элементом будет objects,
	// так что все новые корневые элементы (format_version, global_options) будут добавляться после него. Чтобы Qt
	// могла прочитать их - оборачиваем весь XML в корневой элемент wrapper.
	xmlStr.prepend("<wrapper>");
	xmlStr.append("</wrapper>");

	QDomDocument doc;
	doc.setContent(xmlStr);
	QDomElement root = doc.documentElement();
	
	bool success = readFormatVersion(root);
	success = readGlobalOptions(root);
	success = readObjects(root);

	mod = false;
	return success;
}
bool Document::save(QString file_name)
{
	QDomDocument doc;
	
	writeObjects(doc);
	writeFormatVersion(doc);
	writeGlobalOptions(doc);

	QFile out(file_name);
	out.open(QIODevice::WriteOnly);
	QTextStream os(&out);
	doc.save(os, QDomNode::CDATASectionNode);
	out.close();

	is_untitled = false;
	cur_file = file_name;
	mod = false;
	return true;
}
void Document::saveObjectAttr(QObject* obj, QDomElement* element) const
{
	int pc = obj->metaObject()->propertyCount();
	for (int i = 0; i < pc; i++)
	{
		if (obj->metaObject()->property(i).isUser())
		{
			QObject* o = obj->metaObject()->property(i).read(obj).value<QObject*>();
			if (o)
			{
				QDomElement sube = element->ownerDocument().createElement(obj->metaObject()->property(i).name());
				element->appendChild(sube);
				saveObjectAttr(o, &sube);
			}
			else
			{
				element->setAttribute(obj->metaObject()->property(i).name(), obj->metaObject()->property(i).read(obj).toString());
			}
		}
	}
}
void Document::loadObjectAttr(QObject* obj, QDomElement* element)
{
	int pc = obj->metaObject()->propertyCount();
	for (int i = 0; i < pc; i++)
	{
		if (obj->metaObject()->property(i).isUser())
		{
			QString name = obj->metaObject()->property(i).name();
			if (element->hasAttribute(name))
			{
				if (obj->metaObject()->property(i).isEnumType())
					obj->metaObject()->property(i).write(obj, element->attribute(name).toInt());
				else
					obj->metaObject()->property(i).write(obj, element->attribute(name));
			}
			else
			{
				QDomElement sube = element->firstChildElement(name);
				if (!sube.isNull())
				{
					if (QObject* o = obj->metaObject()->property(i).read(obj).value<QObject*>())
						loadObjectAttr(o, &sube);
				}
			}
		}
	}
}
void Document::deleteItems(QList<QGraphicsItem *> objects)
{
	modification();
	scene->clearSelection();//чтобы сцена не посылала сигналы об изменении выделения по мере удаления объектов
	//в начале удаляем все арки
	foreach(QGraphicsItem *obj, objects)
	{
		if (dynamic_cast<Arc*>(obj))
		{
			objects.removeAll(obj);
			delete obj;
		}
	}
	foreach(QGraphicsItem *obj, objects)
	{
		objects.removeAll(obj);
		if (Place* p = dynamic_cast<Place*>(obj))
		{
			//places.removeAll(p);
			places.remove(places.indexOf(p));
		}
		else if (Transition* t = dynamic_cast<Transition *>(obj))
		{
			//transitions.removeAll(t);
			transitions.remove(transitions.indexOf(t));
		}
		m_statisticsModel->removeObject(dynamic_cast<Object*>(obj));
		delete obj;
	}	
}
void Document::reset()
{
	foreach (Place* p, places)
		p->reset();
	foreach (Transition* t, transitions)
	{
		t->reset();
		foreach (Arc* a, t->in_arc)
			a->reset();
		foreach (Arc* a, t->out_arc)
			a->reset();
	}
	
}
void Document::append(QDomElement* root, bool selected /*= false*/, QPoint pos /*= QPoint()*/)
{
	modification();
	if(pos.x() < 25) pos.setX(25);
	if(pos.y() < 25) pos.setY(25);
	int pc = places.size(), tc = transitions.size();

	//выясним координаты самого левого самого верхнего элемента
	int minX = INT_MAX, minY = INT_MAX;

	for(uint i = 0; i < root->childNodes().length(); ++i)
	{
		const QDomElement& e = root->childNodes().at(i).toElement();
		int x = INT_MAX, y = INT_MAX;
		if(e.hasAttribute("x")) x = e.attribute("x").toInt();
		if(e.hasAttribute("y")) y = e.attribute("y").toInt();

		if(x < minX) minX = x;
		if(y < minY) minY = y;
	}

	QPoint shift;
	if(minX != INT_MAX && minY != INT_MAX)
	{
		shift = QPoint(pos.x() - minX, pos.y() - minY);
	}
	QDomElement dp = root->firstChildElement("place");
	while (!dp.isNull())
	{
		Place *p = new Place(this, dp.attribute("name"), QPointF(dp.attribute("x").toFloat()+shift.x() ,dp.attribute("y").toFloat()+shift.y()));
		places.append(p);
		scene->addItem(p);
		loadObjectAttr(p, &dp);
		p->setSelected(selected);
		dp = dp.nextSiblingElement("place");
	}
	QDomElement dt = root->firstChildElement("transition");
	while (!dt.isNull())
	{
		Transition *t = new Transition(this, dt.attribute("name"), QPointF(dt.attribute("x").toFloat()+shift.x() ,dt.attribute("y").toFloat()+shift.y()));
		transitions.append(t);
		scene->addItem(t);
		loadObjectAttr(t, &dt);
		t->setSelected(selected);
		dt = dt.nextSiblingElement("transition");
	}
	QDomElement dapt = root->firstChildElement("arc-pt");
	while (!dapt.isNull())
	{
		if (dapt.attribute("place").toInt()+pc < places.size() && dapt.attribute("transition").toInt()+tc < transitions.size())
		{
			ArcPT *a = new ArcPT();
			places[dapt.attribute("place").toInt()+pc]->connectOutArc(a);
			transitions[dapt.attribute("transition").toInt()+tc]->connectInArc(a);
			a->setPos(dapt.attribute("x").toFloat()+shift.x(), dapt.attribute("y").toFloat()+shift.y());
			a->pointset = true;
			loadObjectAttr(a, &dapt);
			a->updateRect();
			scene->addItem(a);
			a->setSelected(selected);
		}
		dapt = dapt.nextSiblingElement("arc-pt");
	}
	QDomElement datp = root->firstChildElement("arc-tp");
	while (!datp.isNull())
	{
		if (datp.attribute("place").toInt()+pc < places.size() && datp.attribute("transition").toInt()+tc < transitions.size())
		{
			ArcTP *a = new ArcTP();
			places[datp.attribute("place").toInt()+pc]->connectInArc(a);
			transitions[datp.attribute("transition").toInt()+tc]->connectOutArc(a);
			a->setPos(datp.attribute("x").toFloat()+shift.x(), datp.attribute("y").toFloat()+shift.y());
			a->pointset = true;
			loadObjectAttr(a, &datp);
			a->updateRect();
			scene->addItem(a);
			a->setSelected(selected);
		}
		datp = datp.nextSiblingElement("arc-tp");
	}
}
QString Document::getXML(QList<QGraphicsItem *> objects)
{
	//раскидаем указатели по 3ем массивам
	QList<Arc*> al;
	QList<Place*> pl;
	QList<Transition*> tl;
	foreach(QGraphicsItem *obj, objects)
	{
		if (Arc* a = dynamic_cast<Arc*>(obj))
		{
			if (a->place->isSelected() && a->transition->isSelected())
				al.append(a);
		}
		else if (Place* p = dynamic_cast<Place*>(obj))
			pl.append(p);
		else if (Transition* t = dynamic_cast<Transition*>(obj))
			tl.append(t);
	}
	//генерируем XML
	QDomDocument doc;
	QDomElement obj = doc.createElement("objects");
	doc.appendChild(obj);
	for (int i = 0; i<pl.count(); i++)
	{
		Place* p = pl[i];
		QDomElement dp = doc.createElement("place");
		obj.appendChild(dp);
		dp.setAttribute("n",i);modification();
		dp.setAttribute("x",p->x());
		dp.setAttribute("y",p->y());
		saveObjectAttr(p, &dp);
	}
	for (int j = 0; j<tl.count(); j++)
	{		
		Transition* t = tl[j];
		QDomElement dt = doc.createElement("transition");
		obj.appendChild(dt);
		dt.setAttribute("n",j);
		dt.setAttribute("x",t->x());
		dt.setAttribute("y",t->y());
		saveObjectAttr(t, &dt);
	}
	foreach (Arc* arc, al)
	{
		QDomElement darc;
		if (dynamic_cast<ArcTP*>(arc))
			darc = doc.createElement("arc-tp");
		else
			darc = doc.createElement("arc-pt");
		obj.appendChild(darc);
		darc.setAttribute("transition",tl.indexOf(dynamic_cast<Transition*>(arc->transition)));
		darc.setAttribute("place",pl.indexOf(dynamic_cast<Place*>(arc->place)));
		darc.setAttribute("x",arc->x());
		darc.setAttribute("y",arc->y());
		saveObjectAttr(arc, &darc);
	}
	return doc.toString();
}
void Document::modification()
{
	mod = true;
}
void Document::placeInsert(QPointF pos)
{
	modification();
	Place* p = new Place(this,QString("p%1").arg(place_n++), pos);
	places.append(p);
	scene->addItem(p);
	scene->clearSelection();
	p->setSelected(true);
	connect(p, SIGNAL(changed()), SLOT(modification()));
}
void Document::transitionInsert(QPointF pos)
{
	modification();
	Transition* t = new Transition(this,QString("t%1").arg(transition_n++), pos);
	transitions.append(t);
	scene->addItem(t);
	scene->clearSelection();
	t->setSelected(true);
	connect(t, SIGNAL(changed()), SLOT(modification()));
}
bool Document::modificated()
{
	return mod;
}

bool Document::areTransitionsNonHolding() const
{
	return m_areTransitionsNonHolding;
}

void Document::setTransitionsNonHolding(bool set)
{
	modification();
	m_areTransitionsNonHolding = set;
}

void Document::formatVersion(int& major, int& minor)
{
	major = m_fromatVersion.major;
	minor = m_fromatVersion.minor;
}

bool Document::readFormatVersion(const QDomElement& root)
{
	QDomElement format = root.firstChildElement("format_version");
	if(!format.isNull())
	{
		int major = format.attribute("major").toInt();
		int minor = format.attribute("minor").toInt();
		m_fromatVersion.major = major;
		m_fromatVersion.minor = minor;
		return true;
	}
	else //иначе это формат из версии 1.1
	{
		m_fromatVersion.major = 1;
		m_fromatVersion.minor = 1;
		return false;
	}
}

bool Document::readGlobalOptions(const QDomElement& root)
{
	QDomElement globalOptions = root.firstChildElement("global_options");
	if(!globalOptions.isNull())
	{
		QDomElement transitionsOptions = globalOptions.firstChildElement("transitions");
		if(!transitionsOptions.isNull())
		{
			m_areTransitionsNonHolding = transitionsOptions.attribute("nonHolding").toInt();
		}
		else
		{
			m_areTransitionsNonHolding = false; // поведение версии 1.1
		}
		return true;
	}
	return false;
}

bool Document::readObjects(const QDomElement& root)
{
	QDomElement objects = root.firstChildElement("objects");
	if(!objects.isNull())
	{
		append(&objects);
		return true;
	}
	return false;
}

void Document::writeObjects(QDomDocument& doc) const
{
	QDomElement obj = doc.createElement("objects");
	doc.appendChild(obj);
	for (int i = 0; i<places.count(); i++)
	{
		Place* p = places[i];
		QDomElement dp = doc.createElement("place");
		obj.appendChild(dp);
		dp.setAttribute("n",i);
		dp.setAttribute("x",p->x());
		dp.setAttribute("y",p->y());
		saveObjectAttr(p, &dp);
	}
	for (int j = 0; j<transitions.count(); j++)
	{		
		Transition* t = transitions[j];
		QDomElement dt = doc.createElement("transition");
		obj.appendChild(dt);
		dt.setAttribute("n",j);
		dt.setAttribute("x",t->x());
		dt.setAttribute("y",t->y());
		saveObjectAttr(t, &dt);
		foreach (Arc* a, t->out_arc)
		{
			ArcTP* arc = static_cast<ArcTP*>(a);
			QDomElement darc = doc.createElement("arc-tp");
			obj.appendChild(darc);
			darc.setAttribute("transition",j);
			darc.setAttribute("place",places.indexOf(dynamic_cast<Place*>(arc->place)));
			darc.setAttribute("x",arc->x());
			darc.setAttribute("y",arc->y());
			saveObjectAttr(arc, &darc);
		}
		foreach (Arc* a, t->in_arc)
		{
			ArcPT* arc = static_cast<ArcPT*>(a);
			QDomElement darc = doc.createElement("arc-pt");
			obj.appendChild(darc);
			darc.setAttribute("transition",j);
			darc.setAttribute("place",places.indexOf(dynamic_cast<Place*>(arc->place)));
			darc.setAttribute("x",arc->x());
			darc.setAttribute("y",arc->y());
			saveObjectAttr(arc, &darc);
		}
	}
}

void Document::writeFormatVersion(QDomDocument& doc) const
{
	QDomElement formatVer = doc.createElement("format_version");
	formatVer.setAttribute("major", Document::FORMAT_VERSION_MAJOR);
	formatVer.setAttribute("minor", Document::FORMAT_VERSION_MINOR);
	doc.appendChild(formatVer);
}

void Document::writeGlobalOptions(QDomDocument& doc) const
{
	QDomElement globalOptions = doc.createElement("global_options");
	QDomElement transitionsOptions = doc.createElement("transitions");
	transitionsOptions.setAttribute("nonHolding", m_areTransitionsNonHolding);
	globalOptions.appendChild(transitionsOptions);
	doc.appendChild(globalOptions);
}
