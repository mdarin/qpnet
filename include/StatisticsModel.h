#ifndef StatisticsModel_h__
#define StatisticsModel_h__

#include <QVector>
#include <QMap>
#include <QStringList>
#include <QPair>
#include <QReadWriteLock>

#include "AbstractDiscreteStatisticsModel.h"
#include "ValueStatisticsRecord.h"
#include "IntervalStatisticsRecord.h"

class Place;
class Transition;
class Object;

class StatisticsModel : public AbstractDiscreteStatisticsModel
{
	Q_OBJECT
public:
	enum
	{
		ObjectPtrRole = Qt::UserRole,
		ObjectBasePtrRole,
		ObjectTypeRole,
		ProbabilityDensityRole,
		CumulativeDistributionRole,
		MeanRole,
		SettingsRole
	};

	enum RecordType
	{
		RecordForPlace,
		RecordForTransition
	};

	StatisticsModel(QObject *parent);
	~StatisticsModel();

	QModelIndex PlacesRootIndex() const;
	QModelIndex TransitionsRootIndex() const;

	virtual int rowCount(const QModelIndex &parent = QModelIndex() ) const;
	virtual int columnCount(const QModelIndex &parent = QModelIndex() ) const;
	virtual QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const;
	virtual QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const;
	virtual QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex() ) const;
	virtual QModelIndex parent(const QModelIndex &child) const;
	virtual bool hasChildren(const QModelIndex &parent = QModelIndex() ) const;
	
	//методы для мест
	void addPlace(const Place* p);	///< Включить сбор статистики для места. Если место уже есть - не делает ничего.
	void addTransition(const Transition* t);	///< Включить сбор статистики для перехода. Если переход уже есть - не делает ничего.
	/** Обновть статистику для места, если оно зарегистрировано.
	  *	Значения статистики изменятся только в том случае, если значение места изменилось с прошлой проверки. 	*/
	void reportPlace(const Place* p);
	/**	Обновить статистику по переходу, если он зарегистрирован. */
	void reportTransition(const Transition* t);
	void commitStatistics();	///< Привести в актуальное состояние все значения статистики.
	void resetStatistics(const Object* o);	///< Сбросить статистику для зарегистрированного объекта, сохранив настройки
	
	void setSettings(const Object* p, const StatisticsSettings& settings);	///< Задать настройки сбора статистики для объекта. Сбрасывает статистику!
	StatisticsSettings settings(const Object* p) const; ///< Получить настройки сбора статистики для объекта.
	void removeObject(const Object* p);	///< Удалить статистику и прекратить её сбор для объекта.

private:
	enum IndexType
	{
		PlaceRootIndex = 42,
		PlaceGeneralIndex,
		TransitionRootIndex,
		TransitionGeneralIndex
	};
	typedef QMap<const Object*, ValueStatisticsRecord> TPlaceRecordMap;
	typedef QMap<const Object*, IntervalStatisticsRecord> TTransitionRecordMap;
	TPlaceRecordMap m_placeRecords;	///< записи статистики для зарегистрированных мест
	TTransitionRecordMap m_transitionRecords; ///< записи статистики для зарегистрированных переходов
	QList<const Object*> m_rowToPlace; ///< соотношение номера строки с указателем на место
	QList<const Object*> m_rowToTransition;	///< соотношение номера строки с указателем на переход

/*	В классе используются минимальные блокировки, исходя из предположения, что все методы, короме 
 *	checkPlace и registerTransitionFire будут вызываться из одного потока (главного потока приложения).
 *	Блокировки доступа к аккумуляторам реализованы в классе StatisticsRecord и его наследниках.	*/
	mutable QReadWriteLock m_PlaceRecordsLock;
	mutable QReadWriteLock m_TransitionRecordsLock;
	
	virtual void doReset();
};

#endif // StatisticsModel_h__