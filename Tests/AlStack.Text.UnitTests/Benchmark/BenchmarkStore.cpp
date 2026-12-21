#include "pch.h"

// 1. Related Header
#include "Benchmark/BenchmarkStore.h"

// 2. Standard Library Includes
#include <string>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkMetricCatalog.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace concurrency;
using namespace Platform;
using namespace Windows::Data::Json;
using namespace Windows::Storage;

namespace
{
	/// <summary>Name of the results file.</summary>
	constexpr wchar_t FileName[] = L"benchmark-results.json";

	/// <summary>Name of the native control in the file.</summary>
	constexpr wchar_t NativeName[] = L"Native";

	/// <summary>Name of the AlStack control in the file.</summary>
	constexpr wchar_t AlStackName[] = L"AlStack";

	/// <summary>Converts results to JSON.</summary>
	/// <param name="session">The results.</param>
	/// <returns>The JSON object.</returns>
	JsonObject^ ToJson(const BenchmarkSession& session)
	{
		JsonArray^ cases = ref new JsonArray();
		for (const BenchmarkCaseResult& result : session.cases)
		{
			JsonObject^ item = ref new JsonObject();
			item->Insert("control", JsonValue::CreateStringValue(ref new String(result.control == BenchmarkControl::Native ? NativeName : AlStackName)));
			for (const BenchmarkMetricInfo& info : BenchmarkMetricCatalog::All())
			{
				const auto value = result.values.find(info.metric);
				if (value != result.values.end())
				{
					item->Insert(ref new String(info.name), JsonValue::CreateNumberValue(value->second));
				}
			}
			cases->Append(item);
		}

		JsonObject^ root = ref new JsonObject();
		root->Insert("lines", JsonValue::CreateNumberValue(session.lines));
		root->Insert("runs", JsonValue::CreateNumberValue(session.runs));
		// A JSON number is a double, which cannot hold every 64-bit time exactly.
		root->Insert("finishedAt", JsonValue::CreateStringValue(session.finishedAt.ToString()));
		root->Insert("cases", cases);
		return root;
	}

	/// <summary>Reads results from JSON.</summary>
	/// <param name="root">The JSON object.</param>
	/// <returns>The results; measurements that no longer exist are ignored.</returns>
	BenchmarkSession FromJson(JsonObject^ root)
	{
		BenchmarkSession session;
		session.lines = static_cast<int>(root->GetNamedNumber("lines"));
		session.runs = static_cast<int>(root->GetNamedNumber("runs"));
		session.finishedAt = std::stoll(root->GetNamedString("finishedAt")->Data());
		for (IJsonValue^ value : root->GetNamedArray("cases"))
		{
			JsonObject^ item = value->GetObject();
			BenchmarkCaseResult result;
			result.control = item->GetNamedString("control") == ref new String(NativeName) ? BenchmarkControl::Native : BenchmarkControl::AlStack;
			for (const BenchmarkMetricInfo& info : BenchmarkMetricCatalog::All())
			{
				String^ name = ref new String(info.name);
				if (item->HasKey(name))
				{
					result.values[info.metric] = item->GetNamedNumber(name);
				}
			}
			session.cases.push_back(result);
		}
		return session;
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

task<void> BenchmarkStore::SaveAsync(const BenchmarkSession& session)
{
	String^ content = ToJson(session)->Stringify();
	return create_task(ApplicationData::Current->LocalFolder->CreateFileAsync(ref new String(FileName), CreationCollisionOption::ReplaceExisting))
		.then([content](StorageFile^ file)
		{
			return create_task(FileIO::WriteTextAsync(file, content));
		}
	);
}

task<BenchmarkSession> BenchmarkStore::LoadAsync()
{
	return create_task(ApplicationData::Current->LocalFolder->TryGetItemAsync(ref new String(FileName)))
		.then([](IStorageItem^ item)
		{
			StorageFile^ file = dynamic_cast<StorageFile^>(item);
			return file == nullptr ? task_from_result<String^>(nullptr) : create_task(FileIO::ReadTextAsync(file));
		}
	).then([](String^ content)
	{
		return content == nullptr ? BenchmarkSession() : FromJson(JsonObject::Parse(content));
	});
}

#pragma endregion // 6. Public Methods