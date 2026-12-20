#pragma once

class DirectXManager;

// すべてのモデルで共有する機能。
class ModelCommon {
public:
	void Initialize(DirectXManager* directXManager);
	DirectXManager* GetDirectXManager() const { return directXManager_; }

private:
	DirectXManager* directXManager_ = nullptr;
};
