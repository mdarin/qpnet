#include "StatisticsModel.h"
#include "place.h"
#include "transitions.h"

StatisticsModel::StatisticsModel(QObject *parent)
: AbstractDiscreteStatisticsModel(parent)
{
}

StatisticsModel::~StatisticsModel()
{

}

QModelIndex StatisticsModel::PlacesRootIndex() const
{
	return createIndex(0, 0, PlaceRootIndex);
}

QModelIndex StatisticsModel::TransitionsRootIndex() const
{
	return createIndex(1, 0, TransitionRootIndex);
}

void StatisticsModel::doReset()
{
	for(TPlaceRecordMap::iterator i = m_placeRecords.begin(); i != m_placeRecords.end(); ++i) i->reset();
	for(TTransitionRecordMap::iterator i = m_transitionRecords.begin(); i != m_transitionRecords.end(); ++i) i->reset();
}

void StatisticsModel::commitStatistics()
{
	for(TPlaceRecordMap::iterator i = m_placeRecords.begin(); i != m_placeRecords.end(); ++i)
	{
		const Place* p = static_cast<const Place*>(i.key());
		i->registerValueChangeCommit(p->getValue(), stepsTotal());
	}
}

//////////////////////////////////////////////////////////////////////////
// для работы модели
//////////////////////////////////////////////////////////////////////////
int StatisticsModel::rowCount(const QModelIndex &parent /*= QModelIndex() */) const
{
	if(parent.isValid())
	{
		if(parent.internalId() == PlaceRootIndex) return m_placeRecords.count();
		else if(parent.internalId() == TransitionRootIndex) return m_transitionRecords.count();
		else return 0;
	}
	else return 2;// два родительских индекса
}

int StatisticsModel::columnCount(const QModelIndex &/*parent*/ /*= QModelIndex() */) const
{
	return 7;
}

QVariant StatisticsModel::data(const QModelIndex &index, int role /*= Qt::DisplayRole*/) const
{
	const IStatisticsProvider* s;
	const Object *obj;

	switch(index.internalId())
	{
	case PlaceRootIndex:
		if(role == Qt::DisplayRole && index.column() == 0) return tr("Places");
		else return QVariant();
	case TransitionRootIndex:
		if(role == Qt::DisplayRole && index.column() == 0) return tr("Transitions");
		else return QVariant();
	case PlaceGeneralIndex:
		{
			//Обработаем эту роль здесь, так как знаем тип записи
			if(role == ObjectTypeRole) return RecordForPlace;

			TPlaceRecordMap::const_iterator i = m_placeRecords.find(m_rowToPlace.at(index.row()));
			Q_ASSERT(i != m_placeRecords.end());
			if(role == ObjectPtrRole)
			{
				QVariant result;
				result.setValue<const Place*>(static_cast<const Place*>(i.key()));
				return result;
			}
			obj = i.key();
			s = &i.value();
		}
		break;
	case TransitionGeneralIndex:
		{
			if(role == ObjectTypeRole) return RecordForTransition;

			TTransitionRecordMap::const_iterator i = m_transitionRecords.find(m_rowToTransition.at(index.row()));
			Q_ASSERT(i != m_transitionRecords.end());
			if(role == ObjectPtrRole)
			{
				QVariant result;
				result.setValue<const Transition*>(static_cast<const Transition*>(i.key()));
				return result;
			}
			obj = i.key();
			s = &i.value();
		}
		break;
	default: return QVariant();
	}

	//Далее - обработка запросов о строчках
	switch(role)
	{
	case Qt::DisplayRole:
		{
			//tr("Name") << tr("Value")  << tr("Min")  << tr("Max") << tr("Mean") << tr("Standard deviation") << tr("Plot");
			switch(index.column())
			{
			case 0: return obj->getName();
			case 1: return s->value();
			case 2: return s->min();
			case 3: return s->max();
			case 4: return QString::number(s->mean(), 'f', 3);
			case 5: return QString::number(s->stdDeviation(), 'f', 3);
			default: return QVariant();
			}
		}
	case ProbabilityDensityRole:
		{
			THistogram hist = s->probDensity();
			QVariant var;
			var.setValue<THistogram>(hist);
			return var;
		}
	case CumulativeDistributionRole:
		{
			THistogram hist = s->cumulativeDistribution();
			QVariant var;
			var.setValue<THistogram>(hist);
			return var;
		}
	case MeanRole: return s->mean();
	case SettingsRole:
		{
			QVariant var;
			var.setValue<StatisticsSettings>(s->settings());
			return var;
		}
	case ObjectBasePtrRole:
		{
			QVariant var;
			var.setValue<const Object*>(obj);
			return var;
		}
	default: return QVariant();
	}
	
	return QVariant();
}

QVariant StatisticsModel::headerData(int section, Qt::Orientation orientation, int role /*= Qt::DisplayRole*/) const
{
	if(orientation == Qt::Horizontal && role == Qt::DisplayRole)
	{
		QStringList headers;
		headers << tr("Name") << tr("Value") << tr("Min") << tr("Max") << tr("Mean") << tr("Standard deviation") << tr("Plot");
		if(section < headers.count()) return headers.at(section);
	}

	return QVariant();
}

QModelIndex StatisticsModel::index(int row, int column, const QModelIndex &parent /*= QModelIndex() */) const
{
	if(parent.isValid())
	{
		if(parent.internalId() == PlaceRootIndex) return createIndex(row, column, PlaceGeneralIndex);
		else if(parent.internalId() == TransitionRootIndex) return createIndex(row, column, TransitionGeneralIndex);
	}
	else
	{//вернём один из родительских индексов
		if(column == 0)
		{
			if(row == 0) return PlacesRootIndex();
			else if(row == 1) return TransitionsRootIndex();
		}
	}
	return QModelIndex();
}

QModelIndex StatisticsModel::parent(const QModelIndex &child) const
{
	if(child.internalId() == PlaceGeneralIndex) return PlacesRootIndex();
	else if(child.internalId() == TransitionGeneralIndex) return TransitionsRootIndex();
	else return QModelIndex();
}

bool StatisticsModel::hasChildren(const QModelIndex &parent /*= QModelIndex() */) const
{
	if(parent.internalId() == PlaceRootIndex || parent.internalId() == TransitionRootIndex || !parent.isValid()) return true;
	else return false;
}


//////////////////////////////////////////////////////////////////////////
// сбор статистики
//////////////////////////////////////////////////////////////////////////
void StatisticsModel::addPlace(const Place* p)
{
	if(m_placeRecords.contains(p)) return;
	beginInsertRows(PlacesRootIndex(), 0, 0);	//сообщим о вставке новой первой строки
	ValueStatisticsRecord record;
	record.registerValueChangeCommit(p->getValue(), stepsTotal());
	m_PlaceRecordsLock.lockForWrite();
	m_placeRecords.insert(p, record);
	m_rowToPlace.prepend(p);
	m_PlaceRecordsLock.unlock();
	endInsertRows();
	p->setReportStatisticsFlag(true);
}


void StatisticsModel::setSettings(const Object* p, const StatisticsSettings& settings)
{
	TPlaceRecordMap::iterator iPlace = m_placeRecords.find(p);
	if(iPlace != m_placeRecords.end()) iPlace->setSettings(settings);
	else
	{
		TTransitionRecordMap::iterator iTrans = m_transitionRecords.find(p);
		if(iTrans != m_transitionRecords.end())	iTrans->setSettings(settings);
	}
}

StatisticsSettings StatisticsModel::settings(const Object* p) const
{
	TPlaceRecordMap::const_iterator iPlace = m_placeRecords.find(p);
	if(iPlace != m_placeRecords.end()) return iPlace->settings();
	else
	{
		TTransitionRecordMap::const_iterator iTrans = m_transitionRecords.find(static_cast<const Transition*>(p));
		if(iTrans != m_transitionRecords.end())	return iTrans->settings();
	}
	return StatisticsSettings::Invalid();
}

void StatisticsModel::removeObject(const Object* p)
{
	p->setReportStatisticsFlag(false);
	TPlaceRecordMap::iterator iPlace = m_placeRecords.find(p);
	if(iPlace != m_placeRecords.end())
	{
		int rowToRemove = m_rowToPlace.indexOf(p);
		beginRemoveRows(PlacesRootIndex(), rowToRemove, rowToRemove);
		m_PlaceRecordsLock.lockForWrite();
		m_placeRecords.erase(iPlace);
		m_rowToPlace.removeAt(rowToRemove);
		m_PlaceRecordsLock.unlock();
		endRemoveRows();
	}
	else
	{
		TTransitionRecordMap::iterator iTrans = m_transitionRecords.find(p);
		if(iTrans != m_transitionRecords.end())
		{
			int rowToRemove = m_rowToTransition.indexOf(p);
			beginRemoveRows(TransitionsRootIndex(), rowToRemove, rowToRemove);
			m_TransitionRecordsLock.lockForWrite();
			m_transitionRecords.erase(iTrans);
			m_rowToTransition.removeAt(rowToRemove);
			m_TransitionRecordsLock.unlock();
			endRemoveRows();
		}
	}
}

void StatisticsModel::reportPlace(const Place* p)
{
	QReadLocker l(&m_PlaceRecordsLock);
	TPlaceRecordMap::iterator i = m_placeRecords.find(p);
	if(i != m_placeRecords.end())
	{
		i->registerValueChange(p->getValue(), stepsTotal());
	}
}

void StatisticsModel::addTransition(const Transition* t)
{
	if(m_transitionRecords.contains(t)) return;
	beginInsertRows(TransitionsRootIndex(), 0, 0);	//сообщим о вставке новой первой строки
	IntervalStatisticsRecord record;
	record.registerEvent(stepsTotal());
	m_TransitionRecordsLock.lockForWrite();
	m_transitionRecords.insert(t, record);
	m_rowToTransition.prepend(t);
	m_TransitionRecordsLock.unlock();
	endInsertRows();
	t->setReportStatisticsFlag(true);
}

void StatisticsModel::reportTransition(const Transition* t)
{
	QReadLocker l(&m_TransitionRecordsLock);
	TTransitionRecordMap::iterator i = m_transitionRecords.find(t);
	if(i != m_transitionRecords.end())
	{
		i->registerEvent(stepsTotal());
	}
}

void StatisticsModel::resetStatistics(const Object* o)
{
	TPlaceRecordMap::iterator iPlace = m_placeRecords.find(o);
	if(iPlace != m_placeRecords.end())
	{
		iPlace->reset();
	}
	else
	{
		TTransitionRecordMap::iterator iTrans = m_transitionRecords.find(static_cast<const Transition*>(o));
		if(iTrans != m_transitionRecords.end())
		{
			iTrans->reset();
		}
	}
}
