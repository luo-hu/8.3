



// 在 bench.cpp 开头添加
#ifndef MORTON_ND_BMI2_ENABLED
#define MORTON_ND_BMI2_ENABLED 1
#endif

#ifndef __BMI2__
#define __BMI2__ 1
#endif

#ifndef __AVX2__
#define __AVX2__ 1
#endif

#include "../utils/datautils.hpp"
#include "../utils/common.hpp"

// 添加调试信息
#ifdef MORTON_ND_BMI2_ENABLED
#pragma message("MORTON_ND_BMI2_ENABLED is defined")
#else
#pragma message("MORTON_ND_BMI2_ENABLED is NOT defined")
#endif

#include "../indexes/nonlearned/nonlearned_index.hpp"
#include "../indexes/learned/learned_index.hpp"
#include "../indexes/learned/zmindex.hpp"

#include "../utils/type.hpp"
#include "query.hpp"

#include <cstddef>
#include <string>
#include <stdlib.h>

#ifndef BENCH_DIM
#define BENCH_DIM 2
#endif

#ifndef PARTITION_NUM
#define PARTITION_NUM 10
#endif

#ifndef INDEX_ERROR_THRESHOLD 
#define INDEX_ERROR_THRESHOLD 64
#endif

using Point = point_t<BENCH_DIM>;
using Points = std::vector<point_t<BENCH_DIM>>;
using Box = box_t<BENCH_DIM>;

// non-learned indices
using RTree = bench::index::RTree<BENCH_DIM>;
using RStarTree = bench::index::RStarTree<BENCH_DIM>;
using KDTree = bench::index::KDTree<BENCH_DIM>;
using ANNKDTree = bench::index::ANNKDTree<BENCH_DIM>;
using QDTree = bench::index::QDTree<BENCH_DIM>;

// grid indices
using UG = bench::index::UG<BENCH_DIM, PARTITION_NUM>;
using EDG = bench::index::EDG<BENCH_DIM, PARTITION_NUM>;

// linear scan
using FS = bench::index::FullScan<BENCH_DIM>;

// learned indices
// note RSMI needs to be compiled individually due to the dependency of an old version of libtorch
// see CMakeLists.txt for more details 
using ZM = bench::index::ZMIndex<BENCH_DIM, INDEX_ERROR_THRESHOLD>;
using MLI = bench::index::MLIndex<BENCH_DIM, INDEX_ERROR_THRESHOLD>;
using IFI = bench::index::IFIndex<BENCH_DIM>;
using Flood = bench::index::Flood<BENCH_DIM, PARTITION_NUM, INDEX_ERROR_THRESHOLD>;
using Lisa = bench::index::LISA2<BENCH_DIM, PARTITION_NUM, INDEX_ERROR_THRESHOLD>;          

struct IndexSet {
    RTree*     rtree;
    RStarTree* rstartree;
    KDTree*    kdtree;
    ANNKDTree* annkdtree;
    QDTree*    qdtree;
    UG*        ug;
    EDG*       edg;
    FS*        fs;
    ZM*        zm;
    MLI*       mli;
    IFI*       ifi;
    Flood*     flood;
    Lisa*      lisa;

    IndexSet() : 
        rtree(nullptr), 
        rstartree(nullptr),
        kdtree(nullptr),
        annkdtree(nullptr),
        qdtree(nullptr),
        ug(nullptr),
        edg(nullptr),
        fs(nullptr),
        zm(nullptr),
        mli(nullptr),
        ifi(nullptr),
        flood(nullptr),
        lisa(nullptr) {}

    ~IndexSet() {
        delete rtree;
        delete kdtree;
        delete annkdtree;
        delete qdtree;
        delete ug;
        delete edg;
        delete fs;
        delete zm;
        delete mli;
        delete ifi;
        delete flood;
        delete lisa;
    }
};


static void build_index(IndexSet& idx_set, const std::string& idx_name, Points& points) {
    if (idx_name.compare("rtree") == 0) {
        idx_set.rtree = new RTree(points);
        return;
    }

    if (idx_name.compare("rstar") == 0) {
        idx_set.rstartree = new RStarTree(points);
        return;
    }

    if (idx_name.compare("kdtree") == 0) {
        idx_set.kdtree = new KDTree(points);
        return;
    }

    if (idx_name.compare("ann") == 0) {
        idx_set.annkdtree = new ANNKDTree(points);
        return;
    }

    if (idx_name.compare("qdtree") == 0) {
        idx_set.qdtree = new QDTree(points);
        return;
    }

    if (idx_name.compare("ug") == 0) {
        idx_set.ug = new UG(points);
        return;
    }

    if (idx_name.compare("edg") == 0) {
        idx_set.edg = new EDG(points);
        return;
    }

    if (idx_name.compare("fs") == 0) {
        idx_set.fs = new FS(points);
        return;
    }

    if (idx_name.compare("zm") == 0) {
        idx_set.zm = new ZM(points);
        return;
    }

    if (idx_name.compare("mli") == 0) {
        idx_set.mli = new MLI(points);
        return;
    }

    if (idx_name.compare("ifi") == 0) {
        idx_set.ifi = new IFI(points);
        return;
    }

    if (idx_name.compare("flood") == 0) {
        idx_set.flood = new Flood(points);
        return;
    }

    if (idx_name.compare("lisa") == 0) {
        idx_set.lisa = new Lisa(points);
        return;
    }

    std::cout << "index name should be one of [rtree, rstar, kdtree, ann, qdtree, ug, edg, fs, zm, mli, ifi, flood, lisa]" << std::endl;
    exit(0);
}
// template<size_t dim>

int main(int argc, char **argv) {
    assert(argc >= 4);

    std::string index = argv[1]; // index name 选择索引类型
    std::string fname = argv[2]; // data file name 数据集
    size_t N = std::stoi(argv[3]); // dataset size  数据大小
    std::string mode = argv[4]; // 查询方式总共就三种 {"range", "knn", "all"}，范围查询，knn查询，或者全都要

    std::cout << "====================================" << std::endl;
    std::cout << "Load data: " << fname << std::endl;
    
    Points points; //using Points = std::vector<point_t<BENCH_DIM>>;  已经被提前定义好
    bench::utils::read_points(points, fname, N);
    //std::vector<std::pair<box_t<dim>,polygon_t<dim>>>& outpairs;
    //bench::utils::read_osmtiger(outpairs, fname);

    // std::vector<std::pair<box_t<2>,polygon_t<2>>> outpairs;
    // bench::utils::read_osmtiger(outpairs, fname);
    IndexSet idx_set;// 管理各种索引的结构体

#ifdef HEAP_PROFILE
    build_index(idx_set, index, points);//根据输入的“索引名称”构建对应的索引
    //build_index(idx_set, index, outpairs);
    return 0;
#endif

#ifndef HEAP_PROFILE
    //确保不同索引的测试条件一致（例如范围查询的 “选择性” 固定为 0.001~0.2，KNN 查询的 K 值固定为 1、10、100 等）
    auto range_queries = bench::query::sample_range_queries(points);// 生成范围查询样本（矩形框）
    auto knn_queries = bench::query::sample_knn_queries(points);// 生成 KNN 查询样本（查询点+K值）

    build_index(idx_set, index, points);
        
    // auto range_queries = bench::query::sample_range_queries(outpairs);
    // auto knn_queries = bench::query::sample_knn_queries(outpairs);

    // build_index(idx_set, index, outpairs);
    

    if (index.compare("rtree") == 0) {
        assert(idx_set.rtree != nullptr);
        if (mode.compare("range") == 0) {
            //对索引执行所有范围查询，统计不同 “选择性”（查询结果占总数据的比例）的平均执行时间，单位微秒
            bench::query::batch_range_queries(*(idx_set.rtree), range_queries);
            //范围查询结果：按 “选择性” 分组（如 0.001~0.01、0.01~0.05 等），输出每组的平均执行时间。例如：Sel=[0.001,0.01] Avg. Time: 25.3 [us]。
            return 0;
        }
        if (mode.compare("knn") == 0) {
            //对索引执行所有 KNN 查询，统计不同 K 值（1、10、100 等）的平均执行时间
            bench::query::batch_knn_queries(*(idx_set.rtree), knn_queries);
            //按 K 值（1、10、100 等），输出每种 K 值的平均执行时间。例如：k=100 Avg. Time: 42.7 [us]。
            return 0;
        }
        if (mode.compare("all") == 0) {
            bench::query::batch_range_queries(*(idx_set.rtree), range_queries);
            bench::query::batch_knn_queries(*(idx_set.rtree), knn_queries);
            return 0;
        }
    }

    if (index.compare("rstar") == 0) {
        assert(idx_set.rstartree != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.rstartree), range_queries);
            return 0;
        }
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.rstartree), knn_queries);
            return 0;
        }
        if (mode.compare("all") == 0) {
            bench::query::batch_range_queries(*(idx_set.rstartree), range_queries);
            bench::query::batch_knn_queries(*(idx_set.rstartree), knn_queries);
            return 0;
        }
    }

    if (index.compare("kdtree") == 0) {
        assert(idx_set.kdtree != nullptr);
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.kdtree), knn_queries);
            return 0;
        }
    }

    if (index.compare("ann") == 0) {
        assert(idx_set.annkdtree != nullptr);
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.annkdtree), knn_queries);
            return 0;
        }
    }

    if (index.compare("qdtree") == 0) {
        assert(idx_set.qdtree != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.qdtree), range_queries);
            return 0;
        }
    }
    
    if (index.compare("ug") == 0) {
        assert(idx_set.ug != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.ug), range_queries);
            return 0;
        }
    }

    if (index.compare("edg") == 0) {
        assert(idx_set.edg != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.edg), range_queries);
            return 0;
        }
    }

    if (index.compare("fs") == 0) {
        assert(idx_set.fs != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.fs), range_queries);
            return 0;
        }
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.fs), knn_queries);
            return 0;
        }
        if (mode.compare("all") == 0) {
            bench::query::batch_range_queries(*(idx_set.fs), range_queries);
            bench::query::batch_knn_queries(*(idx_set.fs), knn_queries);
            return 0;
        }
    }
    
    if (index.compare("zm") == 0) {
        assert(idx_set.zm != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.zm), range_queries);
            return 0;
        }
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.zm), knn_queries);
            return 0;
        }
        if (mode.compare("all") == 0) {
            bench::query::batch_range_queries(*(idx_set.zm), range_queries);
            bench::query::batch_knn_queries(*(idx_set.zm), knn_queries);
            return 0;
        }
    }

    if (index.compare("mli") == 0) {
        assert(idx_set.mli != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.mli), range_queries);
            return 0;
        }
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.mli), knn_queries);
            return 0;
        }
        if (mode.compare("all") == 0) {
            bench::query::batch_range_queries(*(idx_set.mli), range_queries);
            bench::query::batch_knn_queries(*(idx_set.mli), knn_queries);
            return 0;
        }
    }

    if (index.compare("ifi") == 0) {
        assert(idx_set.ifi != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.ifi), range_queries);
            return 0;
        }
    }

    if (index.compare("flood") == 0) {
        assert(idx_set.flood != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.flood), range_queries);
            return 0;
        }
    }

    if (index.compare("lisa") == 0) {
        assert(idx_set.lisa != nullptr);
        if (mode.compare("range") == 0) {
            bench::query::batch_range_queries(*(idx_set.lisa), range_queries);
            return 0;
        }
        if (mode.compare("knn") == 0) {
            bench::query::batch_knn_queries(*(idx_set.lisa), knn_queries);
            return 0;
        }
        if (mode.compare("all") == 0) {
            bench::query::batch_range_queries(*(idx_set.lisa), range_queries);
            bench::query::batch_knn_queries(*(idx_set.lisa), knn_queries);
            return 0;
        }
    }

#endif
}
