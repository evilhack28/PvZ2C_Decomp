//
//  MetricsRecordInserter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "MetricsCollector.h"

/////////////// Lifecycle ///////////////

MetricsRecordInserter::MetricsRecordInserter(Sexy::MetricsManager* i_metricsManager, const std::string& i_tableName, const std::string& i_metricsVersion)
{
	m_metricsManager = i_metricsManager;
	m_metricsManager->BeginReport(i_tableName, i_metricsVersion);
	m_metricsManager->ReportDeviceId("DeviceID");
}

MetricsRecordInserter::~MetricsRecordInserter()
{
	m_metricsManager->EndReport();
}

/////////////// Logic ///////////////

MetricsRecordInserter& MetricsRecordInserter::Add(const std::string& i_fieldName, int i_value)
{
	m_metricsManager->ReportInteger(i_fieldName, i_value);
	return *this;
}

MetricsRecordInserter& MetricsRecordInserter::Add(const std::string& i_fieldName, uint64 i_value)
{
	m_metricsManager->ReportInteger(i_fieldName, i_value);
	return *this;
}

MetricsRecordInserter& MetricsRecordInserter::Add(const std::string& i_fieldName, double i_value)
{
	m_metricsManager->ReportNumber(i_fieldName, i_value);
	return *this;
}

MetricsRecordInserter& MetricsRecordInserter::Add(const std::string& i_fieldName, bool i_value)
{
	m_metricsManager->ReportBoolean(i_fieldName, i_value);
	return *this;
}

MetricsRecordInserter& MetricsRecordInserter::Add(const std::string& i_fieldName, const std::string& i_value)
{
	m_metricsManager->ReportString(i_fieldName, i_value);
	return *this;
}
