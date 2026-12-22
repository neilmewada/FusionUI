#include "Fusion/Object/Object.h"
#include "Fusion/Misc/Assert.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FObject::FObject(FName name) : m_Name(name), m_Uuid(FUuid::Random())
    {
		m_Flags |= EObjectFlags::PendingConstruction;
    }

	void FObject::AttachSubobject(Ref<FObject> subobject)
	{
		if (!subobject)
		{
			return;
		}

		FUSION_ASSERT(subobject.Get() != this, "An object cannot own itself.");

		if (m_Subobjects.Contains(subobject))
			return;

		// An object has a single owner, so attaching it here moves it from its previous outer.
		if (Ref<FObject> oldOuter = subobject->GetOuter())
			oldOuter->DetachSubobject(subobject);

		m_Subobjects.Add(subobject);
		subobject->m_Outer = Ref<FObject>(this);

		OnSubobjectAttached(subobject);
		subobject->OnAttachToOuter();
	}

	void FObject::DetachSubobject(Ref<FObject> subobject)
	{
		if (!subobject)
		{
			return;
		}

		// Removed before the callbacks, because they may modify m_Subobjects.
		if (!m_Subobjects.Remove(subobject))
			return;

		subobject->OnDetachFromOuter();
		OnSubobjectDetached(subobject);

		// A callback may have attached it to another outer already.
		if (subobject->GetOuter().Get() == this)
			subobject->m_Outer = nullptr;
	}

	void FObject::BeginDestroy()
	{
		if (IsPendingDestruction())
			return;

		if (Ref<FObject> parent = GetOuter())
		{
			parent->DetachSubobject(this);
		}
	}

    FObject::~FObject()
	{
		
	}

} // namespace Fusion
