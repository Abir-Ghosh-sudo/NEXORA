#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <stdint.h>

#include "nexora/foundation/byte_buffer.h"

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

static PyModuleDef nexora_native_module = {
    PyModuleDef_HEAD_INIT,
    "_native",
    "Native CPython bindings for the NEXORA C core.",
    -1,
    NULL,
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
