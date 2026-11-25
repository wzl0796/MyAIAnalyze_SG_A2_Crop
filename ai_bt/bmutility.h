//
// Created by xwang on 2022/6/15.
//

#ifndef TEST_BMUTILITY_H
#define TEST_BMUTILITY_H

#include "bmcv_api_ext.h"
#include "bmruntime_interface.h"
#include <string>
#include <vector>
#include <numeric>
#include <assert.h>
#include <iostream>
#include <memory>

namespace bm {
    class BMNNTensor {
        /**
         *  members from bm_tensor {
         *  bm_data_type_t dtype;
            bm_shape_t shape;
            bm_device_mem_t device_mem;
            bm_store_mode_t st_mode;
            }
         */
        bm_handle_t m_handle;

        std::string m_name;
        float *m_cpu_data;
        float m_scale;
        // user must free tensor's device memory by himself.
        bm_tensor_t *m_tensor;
        int m_tensor_elem_count{0};
        int m_tensor_size{0};

        std::vector<int> m_shape;
        int m_dtype{-1};
        bool m_can_mmap{false};

        bool update_shape() {
            bool changed = false;
            if (m_tensor->shape.num_dims == m_shape.size()) {
                for (int i = 0; i < m_tensor->shape.num_dims; ++i) {
                    if (m_shape[i] != m_tensor->shape.dims[i]) {
                        changed = true;
                        break;
                    }
                }
            } else {
                changed = true;
            }

            if (changed) {
                m_shape.assign(m_tensor->shape.dims,
                               m_tensor->shape.dims + m_tensor->shape.num_dims);
                m_tensor_elem_count = std::accumulate(m_shape.begin(), m_shape.end(), 1,
                                                      std::multiplies<int>());
            }
        }

        void update_dtype() {
            if (m_dtype != m_tensor->dtype) {
                switch (m_tensor->dtype) {
                    case BM_FLOAT32:
                    case BM_UINT32:
                    case BM_INT32:
                        m_tensor_size = m_tensor_elem_count << 2;
                        break;
                    case BM_INT16:
                    case BM_UINT16:
                    case BM_FLOAT16:
                        m_tensor_size = m_tensor_elem_count << 1;
                        break;
                    default:
                        m_tensor_size = m_tensor_elem_count;
                }
            }
        }

    public:
        BMNNTensor(bm_handle_t handle, const std::string &name, float scale,
                   bm_tensor_t *tensor, bool can_mmap) : m_handle(handle), m_name(name),
                                          m_cpu_data(nullptr), m_scale(scale),
                                          m_tensor(tensor), m_can_mmap(can_mmap) {
        }

        virtual ~BMNNTensor() {
            if (m_cpu_data == nullptr) return;
            if (m_can_mmap && BM_FLOAT32 == m_tensor->dtype) {
                int tensor_size = bm_mem_get_device_size(m_tensor->device_mem);
                bm_status_t ret = bm_mem_unmap_device_mem(m_handle, m_cpu_data, tensor_size);
                assert(BM_SUCCESS == ret);
            } else {
                delete[] m_cpu_data;
            }
        }

        //int set_device_mem(bm_device_mem_t *mem) {
        //    this->m_tensor->device_mem = *mem;
        //    return 0;
        //}

        const bm_device_mem_t get_device_mem() {
            return this->m_tensor->device_mem;
        }

        int get_count() {
            //m_tensor maybe changed, so change
            update_shape();
            return m_tensor_elem_count;
        }

        int get_size() {
            update_shape();
            update_dtype();
            return m_tensor_size;
        }

        float *get_cpu_data() {
            if (m_cpu_data) return m_cpu_data;
            bm_status_t ret;
            float *pFP32 = nullptr;
            int count = bmrt_shape_count(&m_tensor->shape);
            // in SOC mode, device mem can be mapped to host memory, faster then using d2s
            if (m_can_mmap) {
                if (m_tensor->dtype == BM_FLOAT32) {
                    unsigned long long addr;
                    ret = bm_mem_mmap_device_mem(m_handle, &m_tensor->device_mem, &addr);
                    assert(BM_SUCCESS == ret);
                    ret = bm_mem_invalidate_device_mem(m_handle, &m_tensor->device_mem);
                    assert(BM_SUCCESS == ret);
                    pFP32 = (float *) addr;
                } else if (BM_INT8 == m_tensor->dtype) {
                    int8_t *pI8 = nullptr;
                    unsigned long long addr;
                    ret = bm_mem_mmap_device_mem(m_handle, &m_tensor->device_mem, &addr);
                    assert(BM_SUCCESS == ret);
                    ret = bm_mem_invalidate_device_mem(m_handle, &m_tensor->device_mem);
                    assert(BM_SUCCESS == ret);
                    pI8 = (int8_t *) addr;

                    // dtype convert
                    pFP32 = new float[count];
                    assert(pFP32 != nullptr);
                    for (int i = 0; i < count; ++i) {
                        pFP32[i] = pI8[i] * m_scale;
                    }
                    ret = bm_mem_unmap_device_mem(m_handle, pI8, bm_mem_get_device_size(m_tensor->device_mem));
                    assert(BM_SUCCESS == ret);
                } else {
                    std::cout << "NOT support dtype=" << m_tensor->dtype << std::endl;
                }
            } else {
                // the common method using d2s
                if (m_tensor->dtype == BM_FLOAT32) {
                    pFP32 = new float[count];
                    assert(pFP32 != nullptr);
                    ret = bm_memcpy_d2s_partial(m_handle, pFP32, m_tensor->device_mem, count * sizeof(float));
                    assert(BM_SUCCESS == ret);
                } else if (BM_INT8 == m_tensor->dtype) {
                    int8_t *pI8 = nullptr;
                    int tensor_size = bmrt_tensor_bytesize(m_tensor);
                    pI8 = new int8_t[tensor_size];
                    assert(pI8 != nullptr);

                    // dtype convert
                    pFP32 = new float[count];
                    assert(pFP32 != nullptr);
                    ret = bm_memcpy_d2s_partial(m_handle, pI8, m_tensor->device_mem, tensor_size);
                    assert(BM_SUCCESS == ret);
                    for (int i = 0; i < count; ++i) {
                        pFP32[i] = pI8[i] * m_scale;
                    }
                    delete[] pI8;
                } else {
                    std::cout << "NOT support dtype=" << m_tensor->dtype << std::endl;
                }
            }
            m_cpu_data = pFP32;
            return m_cpu_data;
        }

        const bm_shape_t *get_shape() {
            return &m_tensor->shape;
        }

        bm_data_type_t get_dtype() {
            return m_tensor->dtype;
        }

        float get_scale() {
            return m_scale;
        }

        size_t total() {
            return bmrt_shape_count(&m_tensor->shape);
        }

        int get_num() {
            return m_tensor->shape.dims[0];
        }

        const std::string &get_name() {
            return m_name;
        }

        bm_tensor_t *bm_tensor() {
            return m_tensor;
        }

        //int reshape_nchw(int n, int c, int h, int w) {
        //    return bm_tensor_reshape_NCHW(m_handle, m_tensor, n, c, h, w);
        //}

        //int reshape_nhwc(int n, int c, int h, int w) {
        //    return bm_tensor_reshape_NHWC(m_handle, m_tensor, n, c, h, w);
        //}
    };

    using BMNNTensorPtr = std::shared_ptr<BMNNTensor>;

}
#endif //TEST_BMUTILITY_H
