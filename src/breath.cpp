/////////////////////////////////////////////////////////////////////////////
// Name:        breath.cpp
// Author:      Klaus Rettinghaus
// Created:     2017
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12: AttExtSymAuth and AttExtSymNames (glyph.auth, glyph.uri, glyph.name, glyph.num);
// GetBreathGlyph.
/////////////////////////////////////////////////////////////////////////////

#include "breath.h"

//----------------------------------------------------------------------------

#include <cassert>

//----------------------------------------------------------------------------

#include "doc.h"
#include "functor.h"
#include "smufl.h"
#include "verticalaligner.h"

namespace vrv {

//----------------------------------------------------------------------------
// Breath
//----------------------------------------------------------------------------

static const ClassRegistrar<Breath> s_factory("breath", BREATH);

Breath::Breath()
    : ControlElement(BREATH), TimePointInterface(), AttExtSymAuth(), AttExtSymNames(), AttPlacementRelStaff()
{
    this->RegisterInterface(TimePointInterface::GetAttClasses(), TimePointInterface::IsInterface());
    this->RegisterAttClass(ATT_EXTSYMAUTH);
    this->RegisterAttClass(ATT_EXTSYMNAMES);
    this->RegisterAttClass(ATT_PLACEMENTRELSTAFF);

    this->Reset();
}

Breath::~Breath() {}

void Breath::Reset()
{
    ControlElement::Reset();
    TimePointInterface::Reset();
    this->ResetExtSymAuth();
    this->ResetExtSymNames();
    this->ResetPlacementRelStaff();
}

char32_t Breath::GetBreathGlyph() const
{
    const Resources *resources = this->GetDocResources();
    if (!resources) return SMUFL_E4CE_breathMarkComma;

    // If there is glyph.num, prioritize it
    if (this->HasGlyphNum()) {
        char32_t code = this->GetGlyphNum();
        if (resources->GetGlyph(code)) return code;
    }
    // If there is glyph.name (second priority)
    else if (this->HasGlyphName()) {
        char32_t code = resources->GetGlyphCode(this->GetGlyphName());
        if (resources->GetGlyph(code)) return code;
    }

    // return the comma, as upstream always draws
    return SMUFL_E4CE_breathMarkComma;
}

FunctorCode Breath::Accept(Functor &functor)
{
    return functor.VisitBreath(this);
}

FunctorCode Breath::Accept(ConstFunctor &functor) const
{
    return functor.VisitBreath(this);
}

FunctorCode Breath::AcceptEnd(Functor &functor)
{
    return functor.VisitBreathEnd(this);
}

FunctorCode Breath::AcceptEnd(ConstFunctor &functor) const
{
    return functor.VisitBreathEnd(this);
}

} // namespace vrv
