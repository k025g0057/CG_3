#pragma once

#include <map>
#include <memory>
#include <string>

class DirectXManager;
class Model;
class ModelCommon;

class ModelManager {
public:
	static ModelManager* GetInstance();
	void Initialize(DirectXManager* directXManager);
	void Finalize();
	void LoadModel(const std::string& filePath);
	Model* FindModel(const std::string& filePath) const;

private:
	ModelManager() = default;
	~ModelManager();
	ModelManager(const ModelManager&) = delete;
	ModelManager& operator=(const ModelManager&) = delete;
	static ModelManager* instance_;
	std::unique_ptr<ModelCommon> modelCommon_;
	std::map<std::string, std::unique_ptr<Model>> models_;
};
