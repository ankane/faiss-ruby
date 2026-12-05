#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <faiss/AutoTune.h>
#include <faiss/Index.h>
#include <faiss/IndexFlat.h>
#include <faiss/IndexHNSW.h>
#include <faiss/IndexIDMap.h>
#include <faiss/IndexIVFFlat.h>
#include <faiss/IndexIVFPQ.h>
#include <faiss/IndexIVFPQR.h>
#include <faiss/IndexLSH.h>
#include <faiss/IndexPQ.h>
#include <faiss/IndexScalarQuantizer.h>
#include <faiss/MetricType.h>
#include <faiss/index_io.h>
#include <rice/rice.hpp>

#include "numo.hpp"
#include "utils.h"

namespace Rice::detail {
  template<>
  struct Type<faiss::MetricType> {
    static bool verify() { return true; }
  };

  template<>
  class From_Ruby<faiss::MetricType> {
  public:
    From_Ruby() = default;

    explicit From_Ruby(Arg* arg) : arg_(arg) { }

    double is_convertible(VALUE /*value*/) { return Convertible::Exact; }

    faiss::MetricType convert(VALUE x) {
      std::string s = Object(x).to_s().str();
      if (s == "inner_product") {
        return faiss::METRIC_INNER_PRODUCT;
      } else if (s == "l2") {
        return faiss::METRIC_L2;
      } else {
        throw Rice::Exception(rb_eArgError, "Invalid metric: %s", s.c_str());
      }
    }

  private:
    Arg* arg_ = nullptr;
  };

  template<>
  struct Type<faiss::ScalarQuantizer::QuantizerType> {
    static bool verify() { return true; }
  };

  template<>
  class From_Ruby<faiss::ScalarQuantizer::QuantizerType> {
  public:
    From_Ruby() = default;

    explicit From_Ruby(Arg* arg) : arg_(arg) { }

    double is_convertible(VALUE /*value*/) { return Convertible::Exact; }

    faiss::ScalarQuantizer::QuantizerType convert(VALUE x) {
      std::string s = Object(x).to_s().str();
      if (s == "qt_8bit") {
        return faiss::ScalarQuantizer::QT_8bit;
      } else if (s == "qt_4bit") {
        return faiss::ScalarQuantizer::QT_4bit;
      } else if (s == "qt_8bit_uniform") {
        return faiss::ScalarQuantizer::QT_8bit_uniform;
      } else if (s == "qt_4bit_uniform") {
        return faiss::ScalarQuantizer::QT_4bit_uniform;
      } else if (s == "qt_fp16") {
        return faiss::ScalarQuantizer::QT_fp16;
      } else if (s == "qt_8bit_direct") {
        return faiss::ScalarQuantizer::QT_8bit_direct;
      } else if (s == "qt_6bit") {
        return faiss::ScalarQuantizer::QT_6bit;
      } else {
        throw Rice::Exception(rb_eArgError, "Invalid quantizer type: %s", s.c_str());
      }
    }

  private:
    Arg* arg_ = nullptr;
  };
} // namespace Rice::detail

void init_index(Rice::Module& m) {
  Rice::define_class_under<faiss::Index>(m, "Index")
    .define_method(
      "d",
      [](faiss::Index& self) {
        return self.d;
      })
    .define_method(
      "trained?",
      [](faiss::Index& self) {
        return self.is_trained;
      })
    .define_method(
      "ntotal",
      [](faiss::Index& self) {
        return self.ntotal;
      })
    .define_method(
      "train",
      [](Rice::Object rb_self, numo::SFloat objects) {
        check_frozen(rb_self);

        auto& self = *Rice::Data_Object<faiss::Index>{rb_self};
        size_t n = check_shape(objects, self.d);
        self.train(n, objects.read_ptr());
      })
    .define_method(
      "add",
      [](Rice::Object rb_self, numo::SFloat objects) {
        check_frozen(rb_self);

        auto& self = *Rice::Data_Object<faiss::Index>{rb_self};
        size_t n = check_shape(objects, self.d);
        self.add(n, objects.read_ptr());
      })
    .define_method(
      "add_with_ids",
      [](Rice::Object rb_self, numo::SFloat objects, numo::Int64 ids) {
        check_frozen(rb_self);

        auto& self = *Rice::Data_Object<faiss::Index>{rb_self};
        size_t n = check_shape(objects, self.d);
        if (ids.ndim() != 1 || ids.shape()[0] != n) {
          throw Rice::Exception(rb_eArgError, "expected ids to be 1d array with size %d", n);
        }
        self.add_with_ids(n, objects.read_ptr(), ids.read_ptr());
      })
    .define_method(
      "remove_ids",
      [](Rice::Object rb_self, numo::Int64 ids) {
        check_frozen(rb_self);

        auto& self = *Rice::Data_Object<faiss::Index>{rb_self};
        if (ids.ndim() != 1) {
          throw Rice::Exception(rb_eArgError, "expected ids to be 1d array");
        }
        size_t n = ids.shape()[0];
        faiss::IDSelectorBatch sel(n, ids.read_ptr());
        return self.remove_ids(sel);
      })
    .define_method(
      "search",
      [](Rice::Object rb_self, numo::SFloat objects, int64_t k) {
        auto& self = *Rice::Data_Object<faiss::Index>{rb_self};
        size_t n = check_shape(objects, self.d);
        if (k <= 0) {
          throw Rice::Exception(rb_eArgError, "expected k to be positive");
        }
        if (k >= std::numeric_limits<size_t>::max() / n) {
          throw Rice::Exception(rb_eArgError, "k too large");
        }

        numo::SFloat distances({n, static_cast<size_t>(k)});
        numo::Int64 labels({n, static_cast<size_t>(k)});

        if (rb_self.is_frozen()) {
          // Don't mess with Ruby-owned memory while the GVL is released
          const auto* objects_ptr = objects.read_ptr();
          std::vector<float> objects_vec(objects_ptr, objects_ptr + n * self.d);
          std::vector<float> distances_vec(n * static_cast<size_t>(k));
          std::vector<int64_t> labels_vec(n * static_cast<size_t>(k));

          Rice::detail::no_gvl([&] {
            self.search(n, objects_vec.data(), k, distances_vec.data(), labels_vec.data());
          });

          std::ranges::copy(distances_vec, distances.write_ptr());
          std::ranges::copy(labels_vec, labels.write_ptr());
        } else {
          self.search(n, objects.read_ptr(), k, distances.write_ptr(), labels.write_ptr());
        }

        Rice::Array ret;
        ret.push(std::move(distances), false);
        ret.push(std::move(labels), false);
        return ret;
      })
    .define_method(
      "nprobe=",
      [](Rice::Object rb_self, double val) {
        check_frozen(rb_self);

        auto& self = *Rice::Data_Object<faiss::Index>{rb_self};
        faiss::ParameterSpace().set_index_parameter(&self, "nprobe", val);
      })
    .define_method(
      "reconstruct",
      [](faiss::Index& self, int64_t key) {
        auto d = static_cast<size_t>(self.d);
        numo::SFloat recons({d});
        self.reconstruct(key, recons.write_ptr());
        return recons;
      })
    .define_method(
      "reconstruct_batch",
      [](faiss::Index& self, numo::Int64 ids) {
        if (ids.ndim() != 1) {
          throw Rice::Exception(rb_eArgError, "expected ids to be 1d array");
        }
        auto n = static_cast<size_t>(ids.shape()[0]);
        auto d = static_cast<size_t>(self.d);
        numo::SFloat recons({n, d});
        self.reconstruct_batch(n, ids.read_ptr(), recons.write_ptr());
        return recons;
      })
    .define_method(
      "reconstruct_n",
      [](faiss::Index& self, int64_t i0, int64_t ni) {
        if (ni < 0) {
          throw Rice::Exception(rb_eArgError, "expected n to be non-negative");
        }
        // second condition written this way to avoid overflow
        if (i0 < 0 || i0 > self.ntotal - ni) {
          throw Rice::Exception(rb_eIndexError, "index out of range");
        }
        auto d = static_cast<size_t>(self.d);
        auto n = static_cast<size_t>(ni);
        numo::SFloat recons({n, d});
        self.reconstruct_n(i0, ni, recons.write_ptr());
        return recons;
      })
    .define_method(
      "save",
      [](faiss::Index& self, Rice::String fname) {
        faiss::write_index(&self, fname.c_str());
      })
    .define_singleton_function(
      "load",
      [](Rice::String fname) {
        return faiss::read_index(fname.c_str());
      }, Rice::Return().takeOwnership());

  Rice::define_class_under<faiss::IndexFlatL2, faiss::Index>(m, "IndexFlatL2")
    .define_constructor(Rice::Constructor<faiss::IndexFlatL2, int64_t>());

  Rice::define_class_under<faiss::IndexFlatIP, faiss::Index>(m, "IndexFlatIP")
    .define_constructor(Rice::Constructor<faiss::IndexFlatIP, int64_t>());

  Rice::define_class_under<faiss::IndexHNSWFlat, faiss::Index>(m, "IndexHNSWFlat")
    .define_constructor(Rice::Constructor<faiss::IndexHNSWFlat, int, int>())
    .define_constructor(Rice::Constructor<faiss::IndexHNSWFlat, int, int, faiss::MetricType>());

  Rice::define_class_under<faiss::IndexIVFFlat, faiss::Index>(m, "IndexIVFFlat")
    .define_constructor(Rice::Constructor<faiss::IndexIVFFlat, faiss::Index*, size_t, size_t>())
    .define_constructor(Rice::Constructor<faiss::IndexIVFFlat, faiss::Index*, size_t, size_t, faiss::MetricType>());

  Rice::define_class_under<faiss::IndexLSH, faiss::Index>(m, "IndexLSH")
    .define_constructor(Rice::Constructor<faiss::IndexLSH, int64_t, int>());

  Rice::define_class_under<faiss::IndexScalarQuantizer, faiss::Index>(m, "IndexScalarQuantizer")
    .define_constructor(Rice::Constructor<faiss::IndexScalarQuantizer, int, faiss::ScalarQuantizer::QuantizerType>());

  Rice::define_class_under<faiss::IndexPQ, faiss::Index>(m, "IndexPQ")
    .define_constructor(Rice::Constructor<faiss::IndexPQ, int, size_t, size_t>());

  Rice::define_class_under<faiss::IndexIVFScalarQuantizer, faiss::Index>(m, "IndexIVFScalarQuantizer")
    .define_constructor(Rice::Constructor<faiss::IndexIVFScalarQuantizer, faiss::Index*, size_t, size_t, faiss::ScalarQuantizer::QuantizerType>());

  Rice::define_class_under<faiss::IndexIVFPQ, faiss::Index>(m, "IndexIVFPQ")
    .define_constructor(Rice::Constructor<faiss::IndexIVFPQ, faiss::Index*, size_t, size_t, size_t, size_t>())
    .define_constructor(Rice::Constructor<faiss::IndexIVFPQ, faiss::Index*, size_t, size_t, size_t, size_t, faiss::MetricType>());

  Rice::define_class_under<faiss::IndexIVFPQR, faiss::Index>(m, "IndexIVFPQR")
    .define_constructor(Rice::Constructor<faiss::IndexIVFPQR, faiss::Index*, size_t, size_t, size_t, size_t, size_t, size_t>());

  Rice::define_class_under<faiss::ParameterSpace>(m, "ParameterSpace")
    .define_constructor(Rice::Constructor<faiss::ParameterSpace>())
    .define_method(
      "set_index_parameter",
      [](faiss::ParameterSpace& self, faiss::Index* index, Rice::String name, double val) {
        self.set_index_parameter(index, name.str(), val);
      });

  Rice::define_class_under<faiss::IndexIDMap, faiss::Index>(m, "IndexIDMap")
    .define_constructor(Rice::Constructor<faiss::IndexIDMap, faiss::Index*>());

  Rice::define_class_under<faiss::IndexIDMap2, faiss::Index>(m, "IndexIDMap2")
    .define_constructor(Rice::Constructor<faiss::IndexIDMap2, faiss::Index*>())
    .define_method(
      "id_map",
      [](faiss::IndexIDMap2& self) {
        size_t n = self.id_map.size();
        numo::Int64 ids({n});
        std::ranges::copy(self.id_map, ids.write_ptr());
        return ids;
      });

  Rice::define_module_under(m, "CVar")
    .define_singleton_function(
      "distance_compute_blas_threshold",
      []() {
        return faiss::distance_compute_blas_threshold;
      })
    .define_singleton_function(
      "distance_compute_blas_threshold=",
      [](int value) {
        return faiss::distance_compute_blas_threshold = value;
      })
    .define_singleton_function(
      "distance_compute_blas_query_bs",
      []() {
        return faiss::distance_compute_blas_query_bs;
      })
    .define_singleton_function(
      "distance_compute_blas_query_bs=",
      [](int value) {
        return faiss::distance_compute_blas_query_bs = value;
      })
    .define_singleton_function(
      "distance_compute_blas_database_bs",
      []() {
        return faiss::distance_compute_blas_database_bs;
      })
    .define_singleton_function(
      "distance_compute_blas_database_bs=",
      [](int value) {
        return faiss::distance_compute_blas_database_bs = value;
      })
    .define_singleton_function(
      "distance_compute_min_k_reservoir",
      []() {
        return faiss::distance_compute_min_k_reservoir;
      })
    .define_singleton_function(
      "distance_compute_min_k_reservoir=",
      [](int value) {
        return faiss::distance_compute_min_k_reservoir = value;
      });
}
