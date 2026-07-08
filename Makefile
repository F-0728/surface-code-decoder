CXX = clang++
CXXFLAGS = -O3 -std=c++17 -I./blossom5-v2.05.src -I./blossom5-v2.05.src/GEOM

DISTS := 5 7 10 13 15 20
PROBS := 0.01 0.02 0.03 0.04 0.05 0.06 0.07 0.08 0.09 0.10 0.11 0.12 0.13 0.14 0.15 0.16 0.17 0.18 0.19 0.20
STEPS := 2 4 6 8 10 14 20

# Blossom 5 のソースファイル群
BLOSSOM_DIR = ./library/blossom5-v2.05.src
BLOSSOM_SRCS = $(BLOSSOM_DIR)/misc.cpp \
               $(BLOSSOM_DIR)/PMduals.cpp \
               $(BLOSSOM_DIR)/PMexpand.cpp \
               $(BLOSSOM_DIR)/PMinit.cpp \
               $(BLOSSOM_DIR)/PMinterface.cpp \
               $(BLOSSOM_DIR)/PMmain.cpp \
               $(BLOSSOM_DIR)/PMrepair.cpp \
               $(BLOSSOM_DIR)/PMshrink.cpp \
               $(BLOSSOM_DIR)/MinCost/MinCost.cpp \
               $(BLOSSOM_DIR)/GEOM/GPMinit.cpp \
               $(BLOSSOM_DIR)/GEOM/GPMinterface.cpp \
               $(BLOSSOM_DIR)/GEOM/GPMkdtree.cpp \
               $(BLOSSOM_DIR)/GEOM/GPMmain.cpp

# ターゲット（生成する実行ファイル名）
ITER_MWPM = mwpm-iteration.out
SRCS_MWPM = mwpm-iteration.cpp $(BLOSSOM_SRCS)

ITER_GREEDY = greedy-iteration.out
SRCS_GREEDY = greedy-iteration.cpp

ITER_UF = uf-iteration.out
SRCS_UF = uf-iteration.cpp

ONCE_MWPM = mwpm-simulation.out
SRCS_ONCE_MWPM = mwpm-simulation.cpp $(BLOSSOM_SRCS)

# ジョブ名をアルゴリズムごとに分離して動的に生成
JOBS_MWPM   := $(foreach d,$(DISTS),$(foreach p,$(PROBS),job_mwpm_$(d)_$(p)))
JOBS_GREEDY := $(foreach d,$(DISTS),$(foreach p,$(PROBS),job_greedy_$(d)_$(p)))
JOBS_UF     := $(foreach d,$(DISTS),$(foreach p,$(PROBS), $(foreach s,$(STEPS),job_uf_$(d)_$(p)_$(s))))

# 疑似ターゲットの宣言
.PHONY: all clean clean-mwpm clean-greedy clean-uf once iter-mwpm iter-greedy iter-uf run err-rate_dir_mwpm err-rate_dir_greedy err-rate_dir_uf $(JOBS_MWPM) $(JOBS_GREEDY) $(JOBS_UF)

# デフォルトの挙動
all: once

# MWPM版のイテレーション
iter-mwpm: clean-mwpm $(ITER_MWPM) err-rate_dir_mwpm $(JOBS_MWPM)
	@echo "========== MWPMシミュレーションがすべて終了しました =========="

# Greedy版のイテレーション
iter-greedy: clean-greedy $(ITER_GREEDY) err-rate_dir_greedy $(JOBS_GREEDY)
	@echo "========== Greedyシミュレーションがすべて終了しました =========="

# Union-Find版のイテレーション
iter-uf: clean-uf $(ITER_UF) err-rate_dir_uf $(JOBS_UF)
	@echo "========== UFシミュレーションがすべて終了しました =========="

err-rate_dir_mwpm:
	@mkdir -p err-rate/mwpm elapsed-time/mwpm

err-rate_dir_greedy:
	@mkdir -p err-rate/greedy elapsed-time/greedy

err-rate_dir_uf:
	@mkdir -p err-rate/union-find elapsed-time/union-find

err-rate_dir_local_greedy:
	@mkdir -p err-rate/local-greedy elapsed-time/local-greedy

# --- MWPM用のジョブ定義 ---
define JOB_MWPM_template
job_mwpm_$(1)_$(2): $(ITER_MWPM)
	@echo "Running MWPM for DIST=$(1), PROB=$(2)..."
	@./$(ITER_MWPM) $(1) $(2)
endef
$(foreach d,$(DISTS),$(foreach p,$(PROBS),$(eval $(call JOB_MWPM_template,$(d),$(p)))))

# --- Greedy用のジョブ定義 ---
define JOB_GREEDY_template
job_greedy_$(1)_$(2): $(ITER_GREEDY)
	@echo "Running Greedy for DIST=$(1), PROB=$(2)..."
	@./$(ITER_GREEDY) $(1) $(2)
endef
$(foreach d,$(DISTS),$(foreach p,$(PROBS),$(eval $(call JOB_GREEDY_template,$(d),$(p)))))

# --- Union-Find用のジョブ定義 ---
define JOB_UF_template
job_uf_$(1)_$(2)_$(3): $(ITER_UF)
	@echo "Running UF for DIST=$(1), PROB=$(2), STEPS=$(3)..."
	@./$(ITER_UF) $(1) $(2) $(3)
endef
$(foreach d,$(DISTS),$(foreach p,$(PROBS),$(foreach s,$(STEPS),$(eval $(call JOB_UF_template,$(d),$(p),$(s))))))

# 通常版（単発）のビルドと実行
once: clean $(ONCE_MWPM) run

# コンパイルルール
$(ITER_MWPM): $(SRCS_MWPM)
	$(CXX) $(CXXFLAGS) -o $(ITER_MWPM) $(SRCS_MWPM)

$(ONCE_MWPM): $(SRCS_ONCE_MWPM)
	$(CXX) $(CXXFLAGS) -o $(ONCE_MWPM) $(SRCS_ONCE_MWPM)

$(ITER_GREEDY): $(SRCS_GREEDY)
	$(CXX) $(CXXFLAGS) -o $(ITER_GREEDY) $(SRCS_GREEDY)

$(ITER_UF): $(SRCS_UF)
	$(CXX) $(CXXFLAGS) -o $(ITER_UF) $(SRCS_UF)

# 実行ルール
run: $(ONCE_MWPM)
	@echo "\n========== 通常実行結果 =========="
	./$(ONCE_MWPM) 5 0.01
	@echo "=================================="

# --- クリーンルールの細分化 ---

clean-mwpm:
	rm -f $(ITER_MWPM)
	rm -rf err-rate/mwpm elapsed-time/mwpm

clean-greedy:
	rm -f $(ITER_GREEDY)
	rm -rf err-rate/greedy elapsed-time/greedy

clean-uf:
	rm -f $(ITER_UF)
	rm -rf err-rate/union-find elapsed-time/union-find

clean:
	rm -f $(ITER_MWPM) $(ONCE_MWPM) $(ITER_GREEDY) $(ITER_UF)
	rm -rf err-rate elapsed-time
