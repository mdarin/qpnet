#ifndef AbstractDiscreteStatisticsModel_h__
#define AbstractDiscreteStatisticsModel_h__

#include <QAbstractTableModel>
#include <QTimer>

class AbstractDiscreteStatisticsModel : public QAbstractTableModel
{
	Q_OBJECT
public:
	AbstractDiscreteStatisticsModel(QObject *parent);
	~AbstractDiscreteStatisticsModel();

	void reset();	///< Очистить статистику, сбросить счётчик тактов. @todo в дальнейшем сделать хранение нескольких сессий
	void passSteps(int steps);	///< Сообщить о пропуске steps тактов. Счётчик тактов сдвинется на steps.
	void endStep();	///< Сообщить об окончании такта. Cчётчик тактов сдвинется на 1.

	qint64 stepsTotal() const; ///< Вернуть число тактов с начала работы модели.

	virtual void commitStatistics() = 0;	///< Привести в актуальное состояние все значения статистики.

	void enableAutoUpdate(bool enable);	///< Включить/отключить автообновление представлений.
	void setAutoUpdateInterval_ms(int interval_ms);	///< Задать интервал автоматического обновления представлений в миллисекундах.

public slots:
	void updateViews();	///< Обновить все отображения

protected:
	virtual void doReset() = 0; ///< Очистить всю накопленную статистику

private:
	qint64 m_steps;
	QTimer m_autoUpdateTimer;
};
#endif // AbstractDiscreteStatisticsModel_h__