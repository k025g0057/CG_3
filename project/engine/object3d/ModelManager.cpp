#include "ModelManager.h"
#include "Model.h"
#include "ModelCommon.h"
#include <cassert>
#include <filesystem>
#include <utility>

ModelManager* ModelManager::instance_ = nullptr;

ModelManager* ModelManager::GetInstance() {
	if (!instance_) {
		instance_ = new ModelManager();
	}
	return instance_;
}

ModelManager::~ModelManager() = default;

void ModelManager::Initialize(DirectXManager* directXManager) {
	assert(directXManager && !modelCommon_);
	modelCommon_ = std::make_unique<ModelCommon>();
	modelCommon_->Initialize(directXManager);
}

void ModelManager::Finalize() {
	models_.clear();
	modelCommon_.reset();
	delete instance_;
	instance_ = nullptr;
}

void ModelManager::LoadModel(const std::string& filePath) {
	assert(modelCommon_);
	if (models_.contains(filePath)) {
		return;
	}
	const std::filesystem::path path = std::filesystem::path("resources") / filePath;
	auto model = std::make_unique<Model>();
	model->Initialize(modelCommon_.get(), path.parent_path().generic_string(),
		path.filename().generic_string());
	models_.emplace(filePath, std::move(model));
}

Model* ModelManager::FindModel(const std::string& filePath) const {
	const auto it = models_.find(filePath);
	return it != models_.end() ? it->second.get() : nullptr;
}
