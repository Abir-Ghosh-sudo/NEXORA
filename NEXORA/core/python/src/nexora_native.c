#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <stdint.h>
#include <string.h>

#include "nexora/foundation/byte_buffer.h"
#include "nexora/filesystem/filesystem.h"
#include "nexora/runtime/c_api.h"

typedef struct {
    PyObject_HEAD
    nexora_byte_buffer_t buffer;
} NexoraByteBufferObject;

static PyObject *nexora_status_to_exception(nexora_status_t status)
{
    switch (status) {
    case NEXORA_STATUS_OUT_OF_MEMORY:
        return PyErr_NoMemory();
    case NEXORA_STATUS_OVERFLOW:
        PyErr_SetString(PyExc_OverflowError, "NEXORA byte buffer size overflow");
        break;
    case NEXORA_STATUS_INVALID_ARGUMENT:
        PyErr_SetString(PyExc_ValueError, "invalid byte buffer argument");
        break;
    case NEXORA_STATUS_OK:
        PyErr_SetString(PyExc_RuntimeError, "no error was reported");
        break;
    default:
        PyErr_Format(
            PyExc_RuntimeError,
            "NEXORA byte buffer operation failed with status %d",
            (int)status
        );
        break;
    }

    return NULL;
}

static PyObject *nexora_byte_buffer_new(
    PyTypeObject *type,
    PyObject *args,
    PyObject *keywords
)
{
    NexoraByteBufferObject *self;

    if (PyTuple_GET_SIZE(args) != 0 ||
        (keywords != NULL && PyDict_Size(keywords) != 0)) {
        PyErr_SetString(PyExc_TypeError, "ByteBuffer() takes no arguments");
        return NULL;
    }

    self = (NexoraByteBufferObject *)type->tp_alloc(type, 0);
    if (self == NULL) {
        return NULL;
    }

    nexora_byte_buffer_init(&self->buffer);
    return (PyObject *)self;
}

static void nexora_byte_buffer_dealloc(NexoraByteBufferObject *self)
{
    nexora_byte_buffer_dispose(&self->buffer);
    Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject *nexora_py_byte_buffer_append(
    NexoraByteBufferObject *self,
    PyObject *args
)
{
    Py_buffer view;
    nexora_status_t status;

    if (!PyArg_ParseTuple(args, "y*:append", &view)) {
        return NULL;
    }

    if (view.len < 0 ||
        self->buffer.size > (size_t)PY_SSIZE_T_MAX ||
        (size_t)view.len > (size_t)PY_SSIZE_T_MAX - self->buffer.size) {
        PyBuffer_Release(&view);
        PyErr_SetString(PyExc_OverflowError, "Python bytes object is too large");
        return NULL;
    }

    status = nexora_byte_buffer_append(
        &self->buffer,
        (const uint8_t *)view.buf,
        (size_t)view.len
    );
    PyBuffer_Release(&view);

    if (status != NEXORA_STATUS_OK) {
        return nexora_status_to_exception(status);
    }

    Py_RETURN_NONE;
}

static PyObject *nexora_py_byte_buffer_reserve(
    NexoraByteBufferObject *self,
    PyObject *args
)
{
    Py_ssize_t requested_capacity;
    nexora_status_t status;

    if (!PyArg_ParseTuple(args, "n:reserve", &requested_capacity)) {
        return NULL;
    }

    if (requested_capacity < 0) {
        PyErr_SetString(PyExc_ValueError, "capacity must be non-negative");
        return NULL;
    }

    status = nexora_byte_buffer_reserve(
        &self->buffer,
        (size_t)requested_capacity
    );
    if (status != NEXORA_STATUS_OK) {
        return nexora_status_to_exception(status);
    }

    Py_RETURN_NONE;
}

static PyObject *nexora_py_byte_buffer_clear(NexoraByteBufferObject *self, PyObject *args)
{
    (void)args;
    nexora_byte_buffer_clear(&self->buffer);
    Py_RETURN_NONE;
}

static PyObject *nexora_byte_buffer_to_bytes(
    NexoraByteBufferObject *self,
    PyObject *args
)
{
    const char *data;

    (void)args;

    if (self->buffer.size > (size_t)PY_SSIZE_T_MAX) {
        PyErr_SetString(PyExc_OverflowError, "NEXORA byte buffer is too large for Python bytes");
        return NULL;
    }

    data = self->buffer.data == NULL ? "" : (const char *)self->buffer.data;
    return PyBytes_FromStringAndSize(data, (Py_ssize_t)self->buffer.size);
}

static Py_ssize_t nexora_byte_buffer_length(NexoraByteBufferObject *self)
{
    if (self->buffer.size > (size_t)PY_SSIZE_T_MAX) {
        PyErr_SetString(PyExc_OverflowError, "NEXORA byte buffer is too large for len()");
        return -1;
    }

    return (Py_ssize_t)self->buffer.size;
}

static PySequenceMethods nexora_byte_buffer_sequence_methods = {0};

static PyObject *nexora_byte_buffer_get_size(
    NexoraByteBufferObject *self,
    void *closure
)
{
    (void)closure;
    return PyLong_FromSize_t(self->buffer.size);
}

static PyObject *nexora_byte_buffer_get_capacity(
    NexoraByteBufferObject *self,
    void *closure
)
{
    (void)closure;
    return PyLong_FromSize_t(self->buffer.capacity);
}

static PyMethodDef nexora_byte_buffer_methods[] = {
    {
        "append",
        (PyCFunction)nexora_py_byte_buffer_append,
        METH_VARARGS,
        PyDoc_STR("Append bytes-like data to this buffer.")
    },
    {
        "reserve",
        (PyCFunction)nexora_py_byte_buffer_reserve,
        METH_VARARGS,
        PyDoc_STR("Ensure the buffer has at least the requested capacity.")
    },
    {
        "clear",
        (PyCFunction)nexora_py_byte_buffer_clear,
        METH_NOARGS,
        PyDoc_STR("Clear the buffer while retaining its allocated capacity.")
    },
    {
        "to_bytes",
        (PyCFunction)nexora_byte_buffer_to_bytes,
        METH_NOARGS,
        PyDoc_STR("Return a copy of the buffer contents as bytes.")
    },
    {
        "__bytes__",
        (PyCFunction)nexora_byte_buffer_to_bytes,
        METH_NOARGS,
        PyDoc_STR("Return the buffer contents as a bytes object.")
    },
    {NULL, NULL, 0, NULL}
};

static PyGetSetDef nexora_byte_buffer_getsets[] = {
    {
        "size",
        (getter)nexora_byte_buffer_get_size,
        NULL,
        "Number of bytes currently stored.",
        NULL
    },
    {
        "capacity",
        (getter)nexora_byte_buffer_get_capacity,
        NULL,
        "Allocated byte capacity.",
        NULL
    },
    {NULL, NULL, NULL, NULL, NULL}
};

static PyTypeObject NexoraByteBufferType = {
    PyVarObject_HEAD_INIT(NULL, 0)
};



static int nexora_fs_path_argument(PyObject *object, PyObject **path_bytes)
{
    if (!PyUnicode_FSConverter(object, path_bytes)) {
        return 0;
    }
    if (PyBytes_GET_SIZE(*path_bytes) == 0 ||
        memchr(PyBytes_AS_STRING(*path_bytes), '\0',
               (size_t)PyBytes_GET_SIZE(*path_bytes)) != NULL) {
        Py_DECREF(*path_bytes);
        *path_bytes = NULL;
        PyErr_SetString(PyExc_ValueError, "path must be non-empty and contain no null bytes");
        return 0;
    }
    return 1;
}

static PyObject *nexora_fs_status_error(nexora_status_t status, const char *operation)
{
    if (status == NEXORA_STATUS_NOT_FOUND) {
        PyErr_Format(PyExc_FileNotFoundError, "%s: path not found", operation);
    } else if (status == NEXORA_STATUS_OUT_OF_MEMORY) {
        return PyErr_NoMemory();
    } else if (status == NEXORA_STATUS_INVALID_ARGUMENT) {
        PyErr_Format(PyExc_ValueError, "%s: invalid argument", operation);
    } else if (status == NEXORA_STATUS_OVERFLOW) {
        PyErr_Format(PyExc_OverflowError, "%s: size overflow", operation);
    } else {
        PyErr_Format(PyExc_OSError, "%s failed (NEXORA status %d)", operation, (int)status);
    }
    return NULL;
}

static PyObject *nexora_py_fs_read_file(PyObject *module, PyObject *args)
{
    PyObject *path_bytes = NULL;
    PyObject *result = NULL;
    size_t required = 0U;
    nexora_status_t status;
    (void)module;

    if (!PyArg_ParseTuple(args, "O:read_file", &path_bytes) ||
        !nexora_fs_path_argument(path_bytes, &path_bytes)) {
        return NULL;
    }

    status = nexora_fs_file_read(
        PyBytes_AS_STRING(path_bytes), NULL, 0U, &required
    );
    if (status == NEXORA_STATUS_OK && required == 0U) {
        result = PyBytes_FromStringAndSize("", 0);
    } else if (status == NEXORA_STATUS_BUFFER_TOO_SMALL) {
        if (required > (size_t)PY_SSIZE_T_MAX) {
            PyErr_SetString(PyExc_OverflowError, "file is too large for Python bytes");
        } else {
            result = PyBytes_FromStringAndSize(NULL, (Py_ssize_t)required);
            if (result != NULL) {
                size_t actual = 0U;
                status = nexora_fs_file_read(
                    PyBytes_AS_STRING(path_bytes),
                    (uint8_t *)PyBytes_AS_STRING(result),
                    required,
                    &actual
                );
                if (status != NEXORA_STATUS_OK || actual != required) {
                    Py_DECREF(result);
                    result = NULL;
                    if (status == NEXORA_STATUS_OK) {
                        PyErr_SetString(PyExc_OSError, "file changed while being read");
                    } else {
                        (void)nexora_fs_status_error(status, "read_file");
                    }
                }
            }
        }
    } else {
        (void)nexora_fs_status_error(status, "read_file");
    }

    Py_DECREF(path_bytes);
    return result;
}

static PyObject *nexora_py_fs_write_file(PyObject *module, PyObject *args)
{
    PyObject *path_object;
    PyObject *path_bytes = NULL;
    PyObject *data_object;
    Py_buffer view;
    nexora_status_t status;
    (void)module;

    if (!PyArg_ParseTuple(args, "OO:write_file", &path_object, &data_object) ||
        !nexora_fs_path_argument(path_object, &path_bytes)) {
        return NULL;
    }
    if (PyObject_GetBuffer(data_object, &view, PyBUF_SIMPLE) < 0) {
        Py_DECREF(path_bytes);
        return NULL;
    }
    status = nexora_fs_file_write(
        PyBytes_AS_STRING(path_bytes),
        (const uint8_t *)view.buf,
        (size_t)view.len
    );
    PyBuffer_Release(&view);
    Py_DECREF(path_bytes);
    if (status != NEXORA_STATUS_OK) {
        return nexora_fs_status_error(status, "write_file");
    }
    Py_RETURN_NONE;
}

static PyObject *nexora_py_fs_metadata(PyObject *module, PyObject *args)
{
    PyObject *path_object;
    PyObject *path_bytes = NULL;
    PyObject *result;
    nexora_fs_metadata_t metadata;
    nexora_status_t status;
    const char *type_name;
    (void)module;

    if (!PyArg_ParseTuple(args, "O:metadata", &path_object) ||
        !nexora_fs_path_argument(path_object, &path_bytes)) {
        return NULL;
    }
    status = nexora_fs_metadata_get(PyBytes_AS_STRING(path_bytes), &metadata);
    Py_DECREF(path_bytes);
    if (status != NEXORA_STATUS_OK) {
        return nexora_fs_status_error(status, "metadata");
    }

    switch (metadata.type) {
    case NEXORA_FS_ENTRY_REGULAR_FILE: type_name = "file"; break;
    case NEXORA_FS_ENTRY_DIRECTORY: type_name = "directory"; break;
    default: type_name = "other"; break;
    }
    result = Py_BuildValue(
        "{s:K,s:L,s:s}",
        "size_bytes", (unsigned long long)metadata.size_bytes,
        "modified_time", (long long)metadata.modified_time_unix_seconds,
        "type", type_name
    );
    return result;
}

static PyObject *nexora_py_fs_directory_create(PyObject *module, PyObject *args)
{
    PyObject *path_object, *path_bytes = NULL;
    nexora_status_t status;
    (void)module;
    if (!PyArg_ParseTuple(args, "O:directory_create", &path_object) ||
        !nexora_fs_path_argument(path_object, &path_bytes)) return NULL;
    status = nexora_fs_directory_create(PyBytes_AS_STRING(path_bytes));
    Py_DECREF(path_bytes);
    if (status != NEXORA_STATUS_OK) return nexora_fs_status_error(status, "directory_create");
    Py_RETURN_NONE;
}

static PyObject *nexora_py_fs_directory_remove(PyObject *module, PyObject *args)
{
    PyObject *path_object, *path_bytes = NULL;
    nexora_status_t status;
    (void)module;
    if (!PyArg_ParseTuple(args, "O:directory_remove", &path_object) ||
        !nexora_fs_path_argument(path_object, &path_bytes)) return NULL;
    status = nexora_fs_directory_remove(PyBytes_AS_STRING(path_bytes));
    Py_DECREF(path_bytes);
    if (status != NEXORA_STATUS_OK) return nexora_fs_status_error(status, "directory_remove");
    Py_RETURN_NONE;
}

static PyObject *nexora_py_fs_file_remove(PyObject *module, PyObject *args)
{
    PyObject *path_object, *path_bytes = NULL;
    nexora_status_t status;
    (void)module;
    if (!PyArg_ParseTuple(args, "O:file_remove", &path_object) ||
        !nexora_fs_path_argument(path_object, &path_bytes)) return NULL;
    status = nexora_fs_file_remove(PyBytes_AS_STRING(path_bytes));
    Py_DECREF(path_bytes);
    if (status != NEXORA_STATUS_OK) return nexora_fs_status_error(status, "file_remove");
    Py_RETURN_NONE;
}

static PyObject *nexora_py_runtime_initialize(PyObject *module, PyObject *args)
{
    nexora_status_t status;
    (void)module;
    (void)args;
    status = nexora_runtime_initialize();
    if (status == NEXORA_STATUS_OK) {
        Py_RETURN_TRUE;
    }
    if (status == NEXORA_STATUS_ALREADY_INITIALIZED) {
        Py_RETURN_FALSE;
    }
    PyErr_Format(PyExc_RuntimeError, "NEXORA runtime initialization failed (status %d)", (int)status);
    return NULL;
}

static PyObject *nexora_py_runtime_shutdown(PyObject *module, PyObject *args)
{
    nexora_status_t status;
    (void)module;
    (void)args;
    status = nexora_runtime_shutdown();
    if (status == NEXORA_STATUS_OK) {
        Py_RETURN_TRUE;
    }
    if (status == NEXORA_STATUS_ALREADY_STOPPED) {
        Py_RETURN_FALSE;
    }
    PyErr_Format(PyExc_RuntimeError, "NEXORA runtime shutdown failed (status %d)", (int)status);
    return NULL;
}

static PyObject *nexora_py_runtime_is_initialized(PyObject *module, PyObject *args)
{
    (void)module;
    (void)args;
    return PyBool_FromLong(nexora_runtime_is_initialized() != 0);
}

static PyObject *nexora_py_runtime_has_failed(PyObject *module, PyObject *args)
{
    (void)module;
    (void)args;
    return PyBool_FromLong(nexora_runtime_has_failed() != 0);
}

static PyMethodDef nexora_native_methods[] = {
    {"read_file", nexora_py_fs_read_file, METH_VARARGS, PyDoc_STR("Read a complete file and return its contents as bytes.")},
    {"write_file", nexora_py_fs_write_file, METH_VARARGS, PyDoc_STR("Write bytes-like data to a file, replacing existing contents.")},
    {"metadata", nexora_py_fs_metadata, METH_VARARGS, PyDoc_STR("Return file or directory metadata.")},
    {"directory_create", nexora_py_fs_directory_create, METH_VARARGS, PyDoc_STR("Create one directory level.")},
    {"directory_remove", nexora_py_fs_directory_remove, METH_VARARGS, PyDoc_STR("Remove an empty directory.")},
    {"file_remove", nexora_py_fs_file_remove, METH_VARARGS, PyDoc_STR("Remove a regular file.")},
    {"runtime_initialize", nexora_py_runtime_initialize, METH_NOARGS, PyDoc_STR("Initialize the process-wide NEXORA runtime; return false if already initialized.")},
    {"runtime_shutdown", nexora_py_runtime_shutdown, METH_NOARGS, PyDoc_STR("Shut down the process-wide NEXORA runtime; return false if already stopped.")},
    {"runtime_is_initialized", nexora_py_runtime_is_initialized, METH_NOARGS, PyDoc_STR("Return whether the NEXORA runtime is initialized.")},
    {"runtime_has_failed", nexora_py_runtime_has_failed, METH_NOARGS, PyDoc_STR("Return whether the NEXORA runtime has failed.")},
    {NULL, NULL, 0, NULL}
};

static PyModuleDef nexora_native_module = {
    PyModuleDef_HEAD_INIT,
    "_native",
    "Native CPython bindings for the NEXORA C core.",
    -1,
    nexora_native_methods,
    NULL,
    NULL,
    NULL,
    NULL
};

PyMODINIT_FUNC PyInit__native(void)
{
    PyObject *module;

    nexora_byte_buffer_sequence_methods.sq_length =
        (lenfunc)nexora_byte_buffer_length;

    NexoraByteBufferType.tp_name = "nexora.ByteBuffer";
    NexoraByteBufferType.tp_basicsize = sizeof(NexoraByteBufferObject);
    NexoraByteBufferType.tp_itemsize = 0;
    NexoraByteBufferType.tp_flags = Py_TPFLAGS_DEFAULT;
    NexoraByteBufferType.tp_doc = PyDoc_STR("Dynamically sized buffer backed by NEXORA C Foundation.");
    NexoraByteBufferType.tp_new = nexora_byte_buffer_new;
    NexoraByteBufferType.tp_dealloc = (destructor)nexora_byte_buffer_dealloc;
    NexoraByteBufferType.tp_methods = nexora_byte_buffer_methods;
    NexoraByteBufferType.tp_as_sequence = &nexora_byte_buffer_sequence_methods;
    NexoraByteBufferType.tp_getset = nexora_byte_buffer_getsets;

    if (PyType_Ready(&NexoraByteBufferType) < 0) {
        return NULL;
    }

    module = PyModule_Create(&nexora_native_module);
    if (module == NULL) {
        return NULL;
    }

    Py_INCREF(&NexoraByteBufferType);
    if (PyModule_AddObject(
            module,
            "ByteBuffer",
            (PyObject *)&NexoraByteBufferType
        ) < 0) {
        Py_DECREF(&NexoraByteBufferType);
        Py_DECREF(module);
        return NULL;
    }

    return module;
}
