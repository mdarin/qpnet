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

#ifndef modellingmanager_h__
#define modellingmanager_h__

#include <QThread>
#include <QMutex>
#include <QElapsedTimer>
class Document;
class QTimer;

/**	Менеджер моделирования.
  *	Выполняет шаги моделирования над документом.	*/
class ModellingManager : public QObject
{
	Q_OBJECT
public:
	ModellingManager();
	~ModellingManager();
	void setDocument(Document* d);

	bool isIdleSkipOn() const {return m_isIdleSkipOn;};///< Включён ли пропуск пустых тактов

	qint64 currentStep()const {return m_curStep;}

signals:
	void stoped();

public slots:
	void run();		///< Запустить на максимальной скорости
	void slowRun();	///< Запусить на скорости, заданной setRunSpeed
	void stop();	///< Остановить модель. Не возвращает, пока модель не остановится.
	bool step();	///< Сделать один шаг в модели
	void reset();	///< Сообщить о сбросе модели

	void setRunSpeed(int);///< Задать число шагов в секунду для slowRun
	void setIdleSkip(bool on) {m_isIdleSkipOn = on;};///< Включить или выключать пропуск пустых тактов

private:
	/**	Поток, использующийся при запуске модели на максимальной скорости. */
	class runThread: public QThread
	{
	public:
		runThread();
		void setManager(ModellingManager* manager) {this->manager = manager;}

		void run();
		void stop();	///< Возвращает сразу, чтобы дождаться остановки, необходимо вызвать QThread::wait

	private:
		ModellingManager* manager;
		
		bool r;
	}m_thread;

	bool doStep();	///< @return true, если сеть жива
	int doStepIdleSkip(); ///< Выполнить так с пропуском пустых тактов

	Document* doc;
	QTimer *slowRunTimer;	///< По этому таймеру вызывается step() в случае slowRun

	bool m_isIdleSkipOn;
	qint64 m_curStep;
};
#endif // modellingmanager_h__

