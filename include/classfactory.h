// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

template<class T>
class TClassFactory : public IClassFactory
{
	public:
		TClassFactory(void) :
			RefCount(0)
		{
		}

		STDMETHOD(QueryInterface)(REFIID riid, void **ppvObj)
		{
			if (ppvObj == NULL) {
				return(E_POINTER);
			}

			*ppvObj = NULL;

			if (riid == IID_IUnknown) {
				*ppvObj = (void *)((IClassFactory *)this);
			} else if (riid == IID_IClassFactory) {
				*ppvObj = (void *)((IClassFactory *)this);
			}

			if (*ppvObj == NULL) {
				return(E_NOINTERFACE);
			}

			((IClassFactory *)this)->AddRef();

			return(S_OK);
		}

		STDMETHOD_(ULONG, AddRef)(void)
		{
			return(InterlockedIncrement(&RefCount));
		}

		STDMETHOD_(ULONG, Release)(void)
		{
			int count = InterlockedDecrement(&RefCount);
			if (count == 0) {
				delete this;
			}

			return(count);
		}

		STDMETHOD(CreateInstance)(IUnknown *pUnkOuter, REFIID riid, void **ppvObj)
		{
			if (ppvObj == NULL) {
				return(E_INVALIDARG);
			}

			*ppvObj = NULL;
			if (pUnkOuter != NULL) {
				return(CLASS_E_NOAGGREGATION);
			}

			T *obj = new T();
			if (obj == NULL) {
				return(E_OUTOFMEMORY);
			}

			HRESULT hr = obj->QueryInterface(riid, ppvObj);
			if (FAILED(hr)) {
				delete obj;
			}

			return(hr);
		}

		STDMETHOD(LockServer)(BOOL fLock)
		{
			if (fLock) {
				RefCount++;
			} else {
				RefCount--;
			}
			return(S_OK);
		}

	private:
		/*
		 * This is the number of outstanding references to this factory, counting both the
		 * interface pointers handed out and any server locks taken. The factory deletes
		 * itself once the count falls back to zero.
		 */
		LONG RefCount;
};
