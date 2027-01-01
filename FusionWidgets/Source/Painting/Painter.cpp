#include "Fusion/Widgets.h"

#include <cfloat>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	// Credit: Dear ImGui
	static constexpr f32 MinCircleRadius = 0.1f;

	static FVec2 ImBezierCubicCalc(const FVec2& p1, const FVec2& p2, const FVec2& p3, const FVec2& p4, float t)
	{
		float u = 1.0f - t;
		float w1 = u * u * u;
		float w2 = 3 * u * u * t;
		float w3 = 3 * u * t * t;
		float w4 = t * t * t;
		return FVec2(w1 * p1.x + w2 * p2.x + w3 * p3.x + w4 * p4.x, w1 * p1.y + w2 * p2.y + w3 * p3.y + w4 * p4.y);
	}

	static FVec2 ImBezierQuadraticCalc(const FVec2& p1, const FVec2& p2, const FVec2& p3, float t)
	{
		float u = 1.0f - t;
		float w1 = u * u;
		float w2 = 2 * u * t;
		float w3 = t * t;
		return FVec2(w1 * p1.x + w2 * p2.x + w3 * p3.x, w1 * p1.y + w2 * p2.y + w3 * p3.y);
	}

	static void PathBezierCubicCurveToCasteljau(FPainter* painter,
		float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float tess_tol, int level)
	{
		float dx = x4 - x1;
		float dy = y4 - y1;
		float d2 = (x2 - x4) * dy - (y2 - y4) * dx;
		float d3 = (x3 - x4) * dy - (y3 - y4) * dx;
		d2 = (d2 >= 0) ? d2 : -d2;
		d3 = (d3 >= 0) ? d3 : -d3;
		if ((d2 + d3) * (d2 + d3) < tess_tol * (dx * dx + dy * dy))
		{
			painter->PathInsert(FVec2(x4, y4));
		}
		else if (level < 10)
		{
			float x12 = (x1 + x2) * 0.5f, y12 = (y1 + y2) * 0.5f;
			float x23 = (x2 + x3) * 0.5f, y23 = (y2 + y3) * 0.5f;
			float x34 = (x3 + x4) * 0.5f, y34 = (y3 + y4) * 0.5f;
			float x123 = (x12 + x23) * 0.5f, y123 = (y12 + y23) * 0.5f;
			float x234 = (x23 + x34) * 0.5f, y234 = (y23 + y34) * 0.5f;
			float x1234 = (x123 + x234) * 0.5f, y1234 = (y123 + y234) * 0.5f;
			PathBezierCubicCurveToCasteljau(painter, x1, y1, x12, y12, x123, y123, x1234, y1234, tess_tol, level + 1);
			PathBezierCubicCurveToCasteljau(painter, x1234, y1234, x234, y234, x34, y34, x4, y4, tess_tol, level + 1);
		}
	}

	static void PathBezierQuadraticCurveToCasteljau(FPainter* painter,
		float x1, float y1, float x2, float y2, float x3, float y3, float tess_tol, int level)
	{
		float dx = x3 - x1, dy = y3 - y1;
		float det = (x2 - x3) * dy - (y2 - y3) * dx;
		if (det * det * 4.0f < tess_tol * (dx * dx + dy * dy))
		{
			painter->PathInsert(FVec2(x3, y3));
		}
		else if (level < 10)
		{
			float x12 = (x1 + x2) * 0.5f, y12 = (y1 + y2) * 0.5f;
			float x23 = (x2 + x3) * 0.5f, y23 = (y2 + y3) * 0.5f;
			float x123 = (x12 + x23) * 0.5f, y123 = (y12 + y23) * 0.5f;
			PathBezierQuadraticCurveToCasteljau(painter, x1, y1, x12, y12, x123, y123, tess_tol, level + 1);
			PathBezierQuadraticCurveToCasteljau(painter, x123, y123, x23, y23, x3, y3, tess_tol, level + 1);
		}
	}

	FPainter::FPainter(FLayer* layer) : m_Layer(layer)
	{
		m_DrawList = &layer->m_DrawList;
		m_DpiScale = layer->GetDpiScale();
		
		m_Surface = layer->GetWidgetSurface().Get();
		FUSION_ASSERT(m_Surface != nullptr, "Could not get widget's surface in FPainter.");

		m_Application = m_Surface->GetApplication().Get();
		FUSION_ASSERT(m_Application != nullptr, "Could not get application reference in FPainter.");

		m_DrawList->fringeScale = 1.0f;

		for (int i = 0; i < kArcFastTableSize; i++)
		{
			const float a = ((float)i * 2 * (float)M_PI) / (float)kArcFastTableSize;
			m_ArcFastVertex[i] = FVec2(cosf(a), sinf(a));
		}

		m_ArcFastRadiusCutoff = ((m_CircleSegmentMaxError) / (1 - cosf(FMath::PI / FMath::Max((float)(kArcFastTableSize), FMath::PI))));
	}

	void FPainter::ResetState()
	{
		m_CurrentBrush = {};
		m_CurrentPen = {};
		m_CurrentFont = FFont::Regular(FFont::kDefaultFamilyName, FFont::kDefaultPointSize);
		PathClear();
		m_AntiAliased = true;
		m_ClipEnabled = true;
	}

	void FPainter::PushTransform(const FAffineTransform& transform)
	{
		m_TransformStack.Insert(GetCurrentTransform() * transform);
	}

	void FPainter::PopTransform()
	{
		FUSION_ASSERT(!m_TransformStack.IsEmpty(), "PopTransform() called on empty stack.");
		m_TransformStack.RemoveLast();
	}

	FAffineTransform FPainter::GetCurrentTransform()
	{
		return m_TransformStack.IsEmpty() ? FAffineTransform::Identity() : m_TransformStack.Last();
	}

	void FPainter::PathClear()
	{
		ZoneScoped;

		m_Path.Clear();

		m_LocalPathMin = m_PathMin = FVec2(TNumericLimits<f32>::Max(), TNumericLimits<f32>::Max());
		m_LocalPathMax = m_PathMax = FVec2(TNumericLimits<f32>::Min(), TNumericLimits<f32>::Min());
	}

	void FPainter::PathInsert(FVec2 point)
	{
		ZoneScoped;

		FVec2 local = point;

		point = GetCurrentTransform().TransformPoint(point);

		m_Path.Insert(point);

		PathMinMax(point, local);
	}

	void FPainter::PathArcTo(const FVec2& center, float radius, float startAngle, float endAngle)
	{
		ZoneScoped;

		if (radius < MinCircleRadius)
		{
			PathInsert(center);
			return;
		}

		const float arcLength = FMath::Abs(endAngle - startAngle);
		const int circleSegmentCount = CalculateNumCircleSegments(radius);
		const int arcSegmentCount = FMath::Max(FMath::RoundToInt(ceilf(circleSegmentCount * arcLength / (FMath::PI * 2.0f))),
			FMath::RoundToInt(2.0f * FMath::PI / arcLength));

		PathArcTo(center, radius, startAngle, endAngle, arcSegmentCount);
	}

	void FPainter::PathArcToFast(const FVec2& center, float radius, float startAngle, float endAngle)
	{
		ZoneScoped;

		if (radius < MinCircleRadius)
		{
			PathInsert(center);
			return;
		}

		int sampleMin = (int)FMath::Round(startAngle / (FMath::PI * 2.0f) * kArcFastTableSize);
		int sampleMax = (int)FMath::Round(endAngle / (FMath::PI * 2.0f) * kArcFastTableSize);

		PathArcToFastInternal(center, radius, sampleMin, sampleMax, 0);
	}

	void FPainter::PathBezierCubicCurveTo(const FVec2& p1, const FVec2& p2, const FVec2& p3, const FVec2& p4,
		int numSegments)
	{
		if (numSegments == 0)
		{
			// Auto-tessellated
			PathBezierCubicCurveToCasteljau(this, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, p4.x, p4.y, m_CurveTessellationTolerance, 0);
		}
		else
		{
			float totalSteps = 1.0f / (float)numSegments;
			for (int i = 1; i <= numSegments; i++)
			{
				PathInsert(ImBezierCubicCalc(p1, p2, p3, p4, totalSteps * i));
			}
		}
	}

	void FPainter::PathQuadraticCubicCurveTo(const FVec2& p1, const FVec2& p2, const FVec2& p3, int numSegments)
	{
		if (numSegments == 0)
		{
			// Auto-tessellated
			PathBezierQuadraticCurveToCasteljau(this, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, m_CurveTessellationTolerance, 0);
		}
		else
		{
			float totalSteps = 1.0f / (float)numSegments;
			for (int i = 1; i <= numSegments; i++)
			{
				PathInsert(ImBezierQuadraticCalc(p1, p2, p3, totalSteps * i));
			}
		}
	}

	void FPainter::PathRect(FRect rect, FVec4 cornerRadius)
	{
		const FVec2 min = FVec2(rect.left, rect.top);
		const FVec2 max = FVec2(rect.right, rect.bottom);
		const FVec2 rectSize = rect.GetSize();

		cornerRadius.topLeft = FMath::Clamp(cornerRadius.topLeft, 0.0f, rectSize.GetMin() * 0.4999f);
		cornerRadius.topRight = FMath::Clamp(cornerRadius.topRight, 0.0f, rectSize.GetMin() * 0.4999f);
		cornerRadius.bottomRight = FMath::Clamp(cornerRadius.bottomRight, 0.0f, rectSize.GetMin() * 0.4999f);
		cornerRadius.bottomLeft = FMath::Clamp(cornerRadius.bottomLeft, 0.0f, rectSize.GetMin() * 0.4999f);

		if (cornerRadius.GetMax() < 0.5f)
		{
			PathInsert(min);
			PathInsert(FVec2(max.x, min.y));
			PathInsert(max);
			PathInsert(FVec2(min.x, max.y));
		}
		else
		{
			PathArcToFast(FVec2(min.x + cornerRadius.topLeft, min.y + cornerRadius.topLeft),
				cornerRadius.topLeft, FMath::PI, FMath::PI * 1.5f);
			PathArcToFast(FVec2(max.x - cornerRadius.topRight, min.y + cornerRadius.topRight),
				cornerRadius.topRight, FMath::PI * 1.5f, FMath::PI * 2.0f);
			PathArcToFast(FVec2(max.x - cornerRadius.bottomRight, max.y - cornerRadius.bottomRight),
				cornerRadius.bottomRight, 0.0f, FMath::PI * 0.5f);
			PathArcToFast(FVec2(min.x + cornerRadius.bottomLeft, max.y - cornerRadius.bottomLeft),
				cornerRadius.bottomLeft, FMath::PI * 0.5f, FMath::PI);
		}
	}

	void FPainter::PathCircle(const FVec2& center, f32 radius)
	{
		PathArcToFast(center, radius, 0, FMath::PI * 2.0f);

		// The arc ends where it started. Stroking that zero-length segment leaves a spike in the outline.
		if (m_Path.Size() > 1)
			m_Path.RemoveLast();
	}

	bool FPainter::PathFill()
	{
		bool result = PathFillInternal();
		PathClear();
		return result;
	}

	bool FPainter::PathStroke(bool closed)
	{
		bool result = PathStrokeInternal(closed);
		PathClear();
		return result;
	}

	bool FPainter::PathFillAndStroke()
	{
		bool result = PathFillInternal();
		result |= PathStrokeInternal(true);
		PathClear();
		return result;
	}

	void FPainter::StrokeRect(const FRect& rect, const FVec4& cornerRadius)
	{
		PathClear();
		PathRect(rect, cornerRadius);
		PathStroke(true);
	}

	void FPainter::FillRect(const FRect& rect, const FVec4& cornerRadius)
	{
		PathClear();
		PathRect(rect, cornerRadius);
		PathFill();
	}

	void FPainter::FillAndStrokeRect(const FRect& rect, const FVec4& cornerRadius)
	{
		PathClear();
		PathRect(rect, cornerRadius);
		PathFillAndStroke();
	}

	void FPainter::StrokeCircle(const FVec2& center, f32 radius)
	{
		PathClear();
		PathCircle(center, radius);
		PathStroke(true);
	}

	void FPainter::FillCircle(const FVec2& center, f32 radius)
	{
		PathClear();
		PathCircle(center, radius);
		PathFill();
	}

	void FPainter::FillAndStrokeCircle(const FVec2& center, f32 radius)
	{
		PathClear();
		PathCircle(center, radius);
		PathFillAndStroke();
	}

	void FPainter::DrawLine(const FVec2& p1, const FVec2& p2)
	{
		PathClear();
		PathInsert(p1);
		PathInsert(p2);
		PathStroke(false);
	}

	void FPainter::StrokeShape(const FRect& rect, const FShape& shape)
	{
		switch (shape.GetShapeType())
		{
		case EShapeType::None:
			return;
		case EShapeType::Rect:
			StrokeRect(rect, FVec4());
			break;
		case EShapeType::RoundedRect:
			StrokeRect(rect, shape.GetCornerRadius());
			break;
		case EShapeType::Circle:
		{
			FVec2 center = rect.GetCenter();
			f32 radius = rect.GetSize().GetMin() / 2.0f;
			StrokeCircle(center, radius);
		}
		break;
		}
	}

	void FPainter::FillShape(const FRect& rect, const FShape& shape)
	{
		switch (shape.GetShapeType())
		{
		case EShapeType::None:
			return;
		case EShapeType::Rect:
			FillRect(rect, FVec4());
			break;
		case EShapeType::RoundedRect:
			FillRect(rect, shape.GetCornerRadius());
			break;
		case EShapeType::Circle:
		{
			FVec2 center = rect.GetCenter();
			f32 radius = rect.GetSize().GetMin() / 2.0f;
			FillCircle(center, radius);
		}
		break;
		}
	}

	void FPainter::FillAndStrokeShape(const FRect& rect, const FShape& shape)
	{
		switch (shape.GetShapeType())
		{
		case EShapeType::None:
			return;
		case EShapeType::Rect:
			FillAndStrokeRect(rect, FVec4());
			break;
		case EShapeType::RoundedRect:
			FillAndStrokeRect(rect, shape.GetCornerRadius());
			break;
		case EShapeType::Circle:
		{
			FVec2 center = rect.GetCenter();
			f32 radius = rect.GetSize().GetMin() / 2.0f;
			FillAndStrokeCircle(center, radius);
		}
		break;
		}
	}

	bool FPainter::IsRectClipped(const FRect& localRect, f32 margin)
	{
		if (!m_ClipEnabled || m_ClipStack.IsEmpty())
			return false;

		const FUIClipRect& clip = m_DrawList->clipRectArray[m_ClipStack.Last()];

		// local space → layer space → clip-local space in one matrix.
		FMat4 localToClip = clip.clipInverseTransform * GetCurrentTransform().ToMat4();

		FVec2 corners[4] = {
			{ localRect.left,  localRect.top    },
			{ localRect.right, localRect.top    },
			{ localRect.right, localRect.bottom },
			{ localRect.left,  localRect.bottom }
		};

		FVec2 localMin = FVec2(1e9f, 1e9f);
		FVec2 localMax = FVec2(-1e9f, -1e9f);

		for (int i = 0; i < 4; i++)
		{
			FVec4 p = localToClip * FVec4(corners[i].x, corners[i].y, 0.0f, 1.0f);
			localMin.x = FMath::Min(localMin.x, p.x);
			localMin.y = FMath::Min(localMin.y, p.y);
			localMax.x = FMath::Max(localMax.x, p.x);
			localMax.y = FMath::Max(localMax.y, p.y);
		}

		// The margin is not transformed, just like the thickness of a pen.
		const FVec4 unit = clip.clipInverseTransform * FVec4(1.0f, 0.0f, 0.0f, 0.0f);
		margin *= FMath::Sqrt(unit.x * unit.x + unit.y * unit.y);

		return localMax.x + margin < -clip.clipHalfSize.x || localMin.x - margin > clip.clipHalfSize.x ||
			localMax.y + margin < -clip.clipHalfSize.y || localMin.y - margin > clip.clipHalfSize.y;
	}

	void FPainter::PushClip(const FRect& rect, const FShape& shape)
	{
		// Capture parent before pushing so the new clip knows its ancestor
		const int parentClipIndex = GetInnermostClipIndex();
		const int index = (int)m_DrawList->clipRectArray.Size();

		m_ClipStack.Insert(index);

		FVec4 radii = shape.GetCornerRadius();
		FVec2 halfSize = rect.GetSize() / 2.0f;

		if (shape.GetShapeType() == EShapeType::Rect)
		{
			radii = FVec4();
		}
		else if (shape.GetShapeType() == EShapeType::Circle)
		{
			const f32 radius = halfSize.GetMin();
			radii = FVec4(radius);
			halfSize = FVec2(radius, radius);
		}

		FVec2 clipCenter = rect.GetCenter();

		m_DrawList->clipRectArray.Insert(FUIClipRect{
			.clipInverseTransform = (GetCurrentTransform() * FAffineTransform::Translation(clipCenter)).ToMat4().GetInverse(),
			.cornerRadii          = radii,
			.clipHalfSize         = halfSize,
			.parentClipIndex      = parentClipIndex,
		});
	}

	void FPainter::PopClip()
	{
		m_ClipStack.RemoveLast();
	}

	int FPainter::CalculateNumCircleSegments(float radius) const
	{
		//const int radiusIndex = (int)(radius + 0.999999f); // ceil to never reduce accuracy
		return FMath::Clamp((((((int)ceilf(FMath::PI / acosf(1 - FMath::Min((m_CircleSegmentMaxError), (radius)) / (radius)))) + 1) / 2) * 2), 4, 512);
	}

	void FPainter::PathMinMax(FVec2 point, FVec2 localPoint)
	{
		ZoneScoped;

		m_PathMin.x = FMath::Min(point.x, m_PathMin.x);
		m_PathMin.y = FMath::Min(point.y, m_PathMin.y);

		m_PathMax.x = FMath::Max(point.x, m_PathMax.x);
		m_PathMax.y = FMath::Max(point.y, m_PathMax.y);

		m_LocalPathMin.x = FMath::Min(localPoint.x, m_LocalPathMin.x);
		m_LocalPathMin.y = FMath::Min(localPoint.y, m_LocalPathMin.y);

		m_LocalPathMax.x = FMath::Max(localPoint.x, m_LocalPathMax.x);
		m_LocalPathMax.y = FMath::Max(localPoint.y, m_LocalPathMax.y);
	}

	void FPainter::PathArcTo(const FVec2& center, float radius, float startAngle, float endAngle,
		int numSegments)
	{
		if (radius < 0.5f)
		{
			PathInsert(center);
			return;
		}

		for (int i = 0; i <= numSegments; ++i)
		{
			const float angle = startAngle + ((float)i / (float)numSegments) * (endAngle - startAngle);
			PathInsert(FVec2(center.x + FMath::Cos(angle) * radius, center.y + FMath::Sin(angle) * radius));
		}
	}

	void FPainter::PathArcToFastInternal(const FVec2& center, float radius, int sampleMin, int sampleMax, int step)
	{
		if (radius < MinCircleRadius)
		{
			PathInsert(center);
			return;
		}

		// Calculate arc auto segment step size
		if (step <= 0)
			step = kArcFastTableSize / CalculateNumCircleSegments(radius);

		// Make sure we never do steps larger than one quarter of the circle
		step = FMath::Clamp(step, 1, (int)kArcFastTableSize / 4);

		const int sampleRange = abs(sampleMax - sampleMin);
		const int nextStep = step;

		int samples = sampleRange + 1;
		bool extraMaxSample = false;
		if (step > 1)
		{
			samples = sampleRange / step + 1;
			const int overstep = sampleRange % step;

			if (overstep > 0)
			{
				extraMaxSample = true;
				samples++;

				// When we have overstep to avoid awkwardly looking one long line and one tiny one at the end,
				// distribute first step range evenly between them by reducing first step size.
				if (sampleRange > 0)
					step -= (step - overstep) / 2;
			}
		}

		m_Path.Insert(samples, FVec2());

		FVec2* outPtr = m_Path.Data() + (m_Path.Size() - samples);

		int sampleIndex = sampleMin;
		if (sampleIndex < 0 || sampleIndex >= kArcFastTableSize)
		{
			sampleIndex = sampleIndex % kArcFastTableSize;
			if (sampleIndex < 0)
				sampleIndex += kArcFastTableSize;
		}

		if (sampleMax >= sampleMin)
		{
			for (int a = sampleMin; a <= sampleMax; a += step, sampleIndex += step, step = nextStep)
			{
				if (sampleIndex >= kArcFastTableSize)
					sampleIndex -= kArcFastTableSize;

				const FVec2 s = m_ArcFastVertex[sampleIndex];
				outPtr->x = center.x + s.x * radius;
				outPtr->y = center.y + s.y * radius;
				FVec2 local = *outPtr;
				*outPtr = GetCurrentTransform().TransformPoint(*outPtr);
				PathMinMax(*outPtr, local);
				outPtr++;
			}
		}
		else
		{
			for (int a = sampleMin; a >= sampleMax; a -= step, sampleIndex -= step, step = nextStep)
			{
				if (sampleIndex < 0)
					sampleIndex += kArcFastTableSize;

				const FVec2 s = m_ArcFastVertex[sampleIndex];
				outPtr->x = center.x + s.x * radius;
				outPtr->y = center.y + s.y * radius;
				FVec2 local = *outPtr;
				*outPtr = GetCurrentTransform().TransformPoint(*outPtr);
				PathMinMax(*outPtr, local);
				outPtr++;
			}
		}

		if (extraMaxSample)
		{
			int normalizedMaxSample = sampleMax % kArcFastTableSize;
			if (normalizedMaxSample < 0)
				normalizedMaxSample += kArcFastTableSize;

			const FVec2 s = m_ArcFastVertex[normalizedMaxSample];
			outPtr->x = center.x + s.x * radius;
			outPtr->y = center.y + s.y * radius;
			FVec2 local = *outPtr;
			*outPtr = GetCurrentTransform().TransformPoint(*outPtr);
			PathMinMax(*outPtr, local);
			outPtr++;
		}
	}

	bool FPainter::PathStrokeInternal(bool closed)
	{
		if (!m_CurrentPen.IsValid())
			return true;

		ZoneScoped;

		FVec2 localRectSize = FVec2(
			m_LocalPathMax.x - m_LocalPathMin.x,
			m_LocalPathMax.y - m_LocalPathMin.y
		);

		const f32 thickness = m_CurrentPen.GetThickness();

		if (IsRectClipped(FRect::FromSize(m_LocalPathMin, localRectSize), thickness * 0.5f + 1.0f))
			return false;

		const bool isRound = m_CurrentPen.GetCap() == EPenCap::Round;
		EPenStyle style = m_CurrentPen.GetStyle();

		// Dashes without gaps are just a line.
		if ((style == EPenStyle::Dashed || style == EPenStyle::Dotted) && m_CurrentPen.GetDashPattern().Gap < 0.01f)
			style = EPenStyle::Solid;

		FRect minMax = FRect(m_PathMin, m_PathMax);
		if (minMax.GetWidth() <= 0 && minMax.GetHeight() <= 0)
		{
			if (!isRound || m_Path.IsEmpty() || style == EPenStyle::None)
				return true;

			// Two round ends still make a dot. Just long enough to have a direction.
			const FVec2 point = m_Path[0];
			m_Path.Clear();
			m_Path.Insert(point - FVec2(0.025f, 0.0f));
			m_Path.Insert(point + FVec2(0.025f, 0.0f));
			closed = false;
			style = EPenStyle::Solid;
		}

		FColor penColor = m_CurrentPen.GetColor();
		penColor.a *= GetCurrentOpacity();

		u32 color = penColor.ToU32();

		FUIDrawItem drawItem{};
		drawItem.clipRectIndex = GetCurrentClipIndex();

		const bool hasGradient = m_CurrentPen.HasGradient();
		const bool isGradientArcLength = hasGradient && m_CurrentPen.GetGradientSpace() == EGradientSpace::ArcLength;
		const bool isGradientWorldSpace = hasGradient && m_CurrentPen.GetGradientSpace() == EGradientSpace::WorldSpace;

		if (hasGradient)
		{
			const FGradient& g = m_CurrentPen.GetGradient();
			drawItem.shaderType = EUIShaderType::LinearGradient;
			drawItem.gradientStartIndex = (int)m_DrawList->gradientStopArray.Size();
			drawItem.gradientStopCount = (int)g.GetStops().Size();

			for (const auto& stop : g.GetStops())
			{
				m_DrawList->gradientStopArray.Insert({ .packedColor = stop.Color.ToU32(), .position = stop.Position });
			}

			drawItem.data[0] = isGradientArcLength ? 0.0f : m_CurrentPen.GetGradient().GetAngle(); // angle=0: shader computes gradientT = uv.x directly
			drawItem.data[3] = m_CurrentPen.GetGradientOffset(); // data[1] and data[2] hold a brush gradient's start and end
		}
		else
		{
			drawItem.shaderType = EUIShaderType::SolidColor;
		}

		u32 drawItemIndex = m_DrawList->AddDrawItem(drawItem);

		// The gradient both starts and ends at the first point, so that point is needed twice.
		if (style == EPenStyle::Solid && closed && isGradientArcLength)
		{
			m_Path.Insert(m_Path[0]);
		}

		// Pre-compute per-point t values (0→1 along m_Path length) for gradient pens
		m_TempPoints.Clear();
		if (isGradientArcLength)
		{
			const int numPoints = (int)m_Path.Size();
			const int segCount = closed ? numPoints : numPoints - 1;

			f32 totalLength = 0;
			for (int i = 0; i < segCount; i++)
				totalLength += FVec2::Distance(m_Path[i], m_Path[(i + 1) % numPoints]);

			m_TempPoints.Insert(numPoints, 0.0f);
			f32 acc = 0;

			for (int i = 0; i < segCount; i++)
			{
				const int j = (i + 1) % numPoints;
				acc += FVec2::Distance(m_Path[i], m_Path[j]);
				if (j != 0)
					m_TempPoints[j] = totalLength > 0 ? acc / totalLength : 0.0f;
			}
		}

		switch (style)
		{
		case EPenStyle::None:
			return true;
		case EPenStyle::Solid:
		{
			const int numPoints = (int)m_Path.Size();
			const bool repeatsFirstPoint = closed && isGradientArcLength;

			// An open line can still be a whole ring, such as an arc at 100%. Its ends then go on into each other.
			bool joinsAround = repeatsFirstPoint;
			if (!closed && isRound && numPoints > 3 && FVec2::Distance(m_Path[0], m_Path[numPoints - 1]) < 0.01f)
			{
				const FVec2 out = (m_Path[1] - m_Path[0]).GetNormalized();
				const FVec2 in = (m_Path[numPoints - 1] - m_Path[numPoints - 2]).GetNormalized();
				joinsAround = out.x * in.x + out.y * in.y > 0.7f; // a sharper corner looks better round
			}

			m_DrawList->AddPolyLine(m_Path.Data(), numPoints, color, thickness, closed && !repeatsFirstPoint, m_AntiAliased, drawItemIndex,
				isGradientArcLength ? m_TempPoints.Data() : nullptr, isGradientWorldSpace ? &minMax : nullptr,
				{ .JoinsTo = joinsAround ? &m_Path[numPoints - 2] : nullptr, .IsRound = isRound, .OtherEnd = &m_Path[numPoints - 1] },
				{ .JoinsTo = joinsAround ? &m_Path[1] : nullptr, .IsRound = isRound, .OtherEnd = &m_Path[0] });
		}
		break;
		case EPenStyle::Dashed:
		case EPenStyle::Dotted:
			StrokeDashes(closed, color, drawItemIndex, isGradientArcLength, isGradientWorldSpace ? &minMax : nullptr);
			break;
		}

		return true;
	}

	void FPainter::StrokeDashes(bool closed, u32 color, u32 drawItemIndex, bool isGradientArcLength, const FRect* gradientRect)
	{
		const FPen::FDashPattern pattern = m_CurrentPen.GetDashPattern();
		const f32 dashLen = pattern.Length;
		const f32 gapLen = pattern.Gap;

		f32  dashOffset = pattern.Offset;
		bool inDash = pattern.StartsInDash;

		// Each dash is one line with all the path's points inside it, so that it bends around corners without gaps.
		m_DashPoints.Clear();
		m_DashGradientPositions.Clear();
		m_DashStarts.Clear();
		bool isNewDash = true;

		const int numPoints = (int)m_Path.Size();
		const int segCount = closed ? numPoints : numPoints - 1;

		for (int i = 0; i < segCount; ++i)
		{
			const int  nextIdx = (i + 1) % numPoints;
			const FVec2 p0 = m_Path[i];
			const FVec2 p1 = m_Path[nextIdx];
			const f32  segLen = FVec2::Distance(p0, p1);

			if (segLen < 0.001f)
				continue;

			const f32  t0 = isGradientArcLength ? m_TempPoints[i] : 0.0f;
			const f32  t1 = !isGradientArcLength ? 0.0f : nextIdx == 0 ? 1.0f : m_TempPoints[nextIdx]; // back at the first point, the line has gone all the way round

			auto addPoint = [&] (f32 segPos)
			{
				m_DashPoints.Insert(p0 + (p1 - p0) * (segPos / segLen));
				m_DashGradientPositions.Insert(t0 + (t1 - t0) * (segPos / segLen));
			};

			f32 segPos = 0.0f;
			while (segPos < segLen - 0.001f)
			{
				const f32 partLen = FMath::Min(segLen - segPos, (inDash ? dashLen : gapLen) - dashOffset);

				if (inDash)
				{
					if (isNewDash)
					{
						m_DashStarts.Insert((int)m_DashPoints.Size());
						addPoint(segPos);
						isNewDash = false;
					}
					addPoint(segPos + partLen);
				}

				dashOffset += partLen;
				segPos += partLen;

				if (dashOffset >= (inDash ? dashLen : gapLen) - 0.001f)
				{
					dashOffset = 0.0f;
					inDash = !inDash;
					isNewDash = true;
				}
			}
		}

		const int dashCount = (int)m_DashStarts.Size();
		const int dashPointCount = (int)m_DashPoints.Size();

		// The last dash then goes on as the first one. They stay two lines, because the gradient jumps from 1 to 0 between them.
		const bool joinsAround = closed && pattern.StartsInDash && !isNewDash;
		const bool isRound = m_CurrentPen.GetCap() == EPenCap::Round;

		for (int i = 0; i < dashCount; i++)
		{
			const int start = m_DashStarts[i];
			const int end = i + 1 < dashCount ? m_DashStarts[i + 1] : dashPointCount;

			// The ends of the whole line can be close to each other too, so the first and the last dash are neighbors.
			const int previousEnd = i > 0 ? start - 1 : dashPointCount - 1;
			const int nextStart = i + 1 < dashCount ? end : 0;

			m_DrawList->AddPolyLine(m_DashPoints.Data() + start, end - start, color, m_CurrentPen.GetThickness(), false, m_AntiAliased, drawItemIndex,
				isGradientArcLength ? m_DashGradientPositions.Data() + start : nullptr, gradientRect,
				{ .JoinsTo = joinsAround && i == 0 ? &m_DashPoints[dashPointCount - 2] : nullptr, .IsRound = isRound, .OtherEnd = &m_DashPoints[previousEnd] },
				{ .JoinsTo = joinsAround && i == dashCount - 1 ? &m_DashPoints[1] : nullptr, .IsRound = isRound, .OtherEnd = &m_DashPoints[nextStart] });
		}
	}

	bool FPainter::PathFillInternal()
	{
		if (m_Path.IsEmpty() || m_CurrentBrush.GetBrushStyle() == EBrushStyle::None)
		{
			return true;
		}

		ZoneScoped;

		FVec2 localRectSize = FVec2(
			m_LocalPathMax.x - m_LocalPathMin.x,
			m_LocalPathMax.y - m_LocalPathMin.y
		);

		if (IsRectClipped(FRect::FromSize(m_LocalPathMin, localRectSize)))
			return false;

		if (localRectSize.width <= 0 || localRectSize.height <= 0)
			return true;

		FColor brushColor = m_CurrentBrush.GetColor();
		brushColor.a *= GetCurrentOpacity();

		u32 color = brushColor.ToU32();

		// First item will always be a SolidFill shader.
		u32 drawItemIndex = 0;

		FAffineTransform inverseTransform = GetCurrentTransform().Inverse();

		FDelegate<FVec2(FVec2)> uvDelegate = [this, inverseTransform](FVec2 point)
			{
				return (inverseTransform.TransformPoint(point) - m_LocalPathMin) / (m_LocalPathMax - m_LocalPathMin);
			};

		switch (m_CurrentBrush.GetBrushStyle())
		{
		case EBrushStyle::None:
			return true;
		case EBrushStyle::SolidFill:
			{
				FUIDrawItem drawItem{};
				drawItem.clipRectIndex = GetCurrentClipIndex();
				drawItem.shaderType = EUIShaderType::SolidColor;

				drawItemIndex = m_DrawList->AddDrawItem(drawItem);
			}
		break;
		case EBrushStyle::Image:
			{
				FUIDrawItem drawItem{};
				drawItem.clipRectIndex = GetCurrentClipIndex();
				drawItem.shaderType = EUIShaderType::Texture;
				
				FImageAtlas* imageAtlas = m_Application->GetImageAtlas().Get();
				FUSION_ASSERT(imageAtlas != nullptr, "Image Atlas not found!");

				FImageAtlas::FAtlasItem resolvedImage = imageAtlas->FindImage(m_CurrentBrush.GetImagePath());
				if (!resolvedImage.IsValid())
					return true;

				drawItem.textureIndex = resolvedImage.layerIndex;
				drawItem.drawItemFlags = EUIDrawItemFlags::None;

				FVec2 brushPos = m_CurrentBrush.GetBrushPosition();
				FVec2 brushSize = m_CurrentBrush.GetBrushSize();
				EBrushTiling brushTiling = m_CurrentBrush.GetBrushTiling();
				EImageFit imageFit = m_CurrentBrush.GetImageFit();

				const bool tileX = FEnumHasFlag(brushTiling, EBrushTiling::TileX);
				const bool tileY = FEnumHasFlag(brushTiling, EBrushTiling::TileY);

				const bool autoSizeX = brushSize.x < -FLT_EPSILON;
				const bool autoSizeY = brushSize.y < -FLT_EPSILON;

				FVec2 imageSize = FVec2((f32)resolvedImage.width, (f32)resolvedImage.height) / m_DpiScale;

				if (tileX) drawItem.drawItemFlags |= EUIDrawItemFlags::TextureTileX;
				if (tileY) drawItem.drawItemFlags |= EUIDrawItemFlags::TextureTileY;

				drawItem.data[0] = resolvedImage.uvMin.x; drawItem.data[1] = resolvedImage.uvMin.y;
				drawItem.data[2] = resolvedImage.uvMax.x; drawItem.data[3] = resolvedImage.uvMax.y;

				FVec2 fitOffset = FVec2(0, 0);
				FVec2 fitSize = FVec2(1, 1);

				// TODO: apply image fit + tiling

				if (autoSizeX) brushSize.x = imageSize.x;
				if (autoSizeY) brushSize.y = imageSize.y;

				if (imageFit == EImageFit::Fill)
				{
					fitSize.x = tileX ? brushSize.x / localRectSize.x : 1.0f;
					fitSize.y = tileY ? brushSize.y / localRectSize.y : 1.0f;

					fitOffset.x = (1.0f - fitSize.x) * brushPos.x;
					fitOffset.y = (1.0f - fitSize.y) * brushPos.y;
				}
				else if (imageFit == EImageFit::Auto)
				{
					fitSize.x = (brushSize.x > 0 && localRectSize.x > 0) ? (brushSize.x / localRectSize.x) : 1.0f;
					fitSize.y = (brushSize.y > 0 && localRectSize.y > 0) ? (brushSize.y / localRectSize.y) : 1.0f;

					fitOffset.x = (1.0f - fitSize.x) * brushPos.x;
					fitOffset.y = (1.0f - fitSize.y) * brushPos.y;
				}
				else if (imageFit == EImageFit::Contain || imageFit == EImageFit::Cover)
				{
					const f32 scale = imageFit == EImageFit::Contain
						? FMath::Min(localRectSize.x / brushSize.x, localRectSize.y / brushSize.y)
						: FMath::Max(localRectSize.x / brushSize.x, localRectSize.y / brushSize.y);

					fitSize.x = (brushSize.x * scale) / localRectSize.x;
					fitSize.y = (brushSize.y * scale) / localRectSize.y;
					fitOffset.x = (1.0f - fitSize.x) * brushPos.x;
					fitOffset.y = (1.0f - fitSize.y) * brushPos.y;

					drawItem.drawItemFlags |= imageFit == EImageFit::Contain
						? EUIDrawItemFlags::ImageFitContain
						: EUIDrawItemFlags::ImageFitCover;
				}

				drawItem.data[4] = fitOffset.x; drawItem.data[5] = fitOffset.y;
				drawItem.data[6] = fitSize.x; drawItem.data[7] = fitSize.y;

				drawItemIndex = m_DrawList->AddDrawItem(drawItem);
			}
		break;
		case EBrushStyle::Gradient:
			{
				FUIDrawItem drawItem{};
				drawItem.clipRectIndex = GetCurrentClipIndex();
				drawItem.gradientStartIndex = (int)m_DrawList->gradientStopArray.Size();
				drawItem.gradientStopCount = (int)m_CurrentBrush.GetGradient().GetStops().Size();

				switch (m_CurrentBrush.GetGradient().GetType())
				{
				case EGradientType::Linear:
					drawItem.shaderType = EUIShaderType::LinearGradient;
					break;
				case EGradientType::Radial:
					drawItem.shaderType = EUIShaderType::RadialGradient;
					break;
				case EGradientType::Conical:
					drawItem.shaderType = EUIShaderType::ConicGradient;
					break;
				}

				if (drawItem.gradientStopCount < 2)
					return true;

				for (const auto& stop : m_CurrentBrush.GetGradient().GetStops())
				{
					m_DrawList->gradientStopArray.Insert({ .packedColor = stop.Color.ToU32(), .position = stop.Position });
				}

				const FGradient& gradient = m_CurrentBrush.GetGradient();
				drawItem.data[0] = gradient.GetAngle();
				drawItem.data[1] = gradient.IsLinear() ? gradient.GetStartPoint() : gradient.GetCenter().x;
				drawItem.data[2] = gradient.IsLinear() ? gradient.GetEndPoint()   : gradient.GetCenter().y;
				if (gradient.IsRadial())
					drawItem.data[3] = gradient.GetRadius();
				drawItem.data[4] = localRectSize.x; // only conical gradients need the size
				drawItem.data[5] = localRectSize.y;

				drawItemIndex = m_DrawList->AddDrawItem(drawItem);
			}
		break;
		default:
			return true;
		}
		
		m_DrawList->AddConvexPolyFilled(m_Path.Data(), (int)m_Path.Size(), color, m_AntiAliased, drawItemIndex, uvDelegate);

		return true;
	}

	void FPainter::DrawText(const FVec2& pos, const FString& text)
	{
		ZoneScoped;

		FFontAtlas* atlas = m_Application->GetFontAtlas().Get();
		FUSION_ASSERT(atlas != nullptr, "Font Atlas not found!");

		const f32 scale = m_CurrentFont.GetPointSize() / (f32)FFontAtlas::kSdfRenderSize;

		u32 color = m_CurrentPen.GetColor().ToU32();

		FAffineTransform transform = GetCurrentTransform();
		f32 cursorX = pos.x;
		f32 cursorY = pos.y;

		FUIDrawItem drawItem = {
			.shaderType = EUIShaderType::SDFText,
			.textureIndex = 0,
			.samplerIndex = 0,
			.drawItemFlags = EUIDrawItemFlags::None,
			.clipRectIndex = GetCurrentClipIndex(),
			.gradientStartIndex = 0,
			.gradientStopCount = 0,
			.userFlags = 0,
			.data = {}
		};
		drawItem.data[0] = FFontAtlas::kPxRange;
		drawItem.data[1] = FFontAtlas::kAtlasSize;

		u32 drawItemIndex = m_DrawList->AddDrawItem(drawItem);

		for (char32_t codepoint : text.Codepoints())
		{
			FGlyph glyph = atlas->FindOrAddGlyph(m_CurrentFont, codepoint);
			if (!glyph.IsValid())
				continue;

			f32 quadW = glyph.Width * scale;
			f32 quadH = glyph.Height * scale;

			f32 localX = cursorX + glyph.BearingX * scale;
			f32 localY = cursorY - glyph.BearingY * scale;  // cursorY is the baseline

			if (IsRectClipped(FRect::FromSize(localX, localY, quadW, quadH)))
			{
				cursorX += (f32)glyph.Advance * scale;
				continue;
			}

			f32 u0 = (f32)glyph.X / glyph.AtlasSize;
			f32 v0 = (f32)glyph.Y / glyph.AtlasSize;
			f32 u1 = (f32)(glyph.X + glyph.Width) / glyph.AtlasSize;
			f32 v1 = (f32)(glyph.Y + glyph.Height) / glyph.AtlasSize;

			if (drawItem.textureIndex != glyph.AtlasLayerIndex)
			{
				drawItem.textureIndex = glyph.AtlasLayerIndex;
				drawItemIndex = m_DrawList->AddDrawItem(drawItem);
			}

			FVec2 tl = transform.TransformPoint(FVec2(localX,         localY));
			FVec2 tr = transform.TransformPoint(FVec2(localX + quadW, localY));
			FVec2 br = transform.TransformPoint(FVec2(localX + quadW, localY + quadH));
			FVec2 bl = transform.TransformPoint(FVec2(localX,         localY + quadH));

			m_DrawList->AddQuadPoints(tl, tr, br, bl, FVec2(u0, v0), FVec2(u1, v1), color, drawItemIndex);

			cursorX += (f32)glyph.Advance * scale;
		}
	}

	void FPainter::DrawText(const FRect& rect, const FString& text,
	                        ETextWrap wrap, EHAlign hAlign, EVAlign vAlign)
	{
		if (text.IsEmpty())
			return;

		ZoneScoped;

		FFontAtlas* atlas = m_Application->GetFontAtlas().Get();
		FUSION_ASSERT(atlas != nullptr, "Font Atlas not found!");

		const f32 scale    = m_CurrentFont.GetPointSize() / (f32)FFontAtlas::kSdfRenderSize;
		const f32 rectWidth = rect.GetSize().x;

		const FFontMetrics fontMetrics = atlas->GetScaledMetrics(m_CurrentFont);
		const f32 ascender   = fontMetrics.Ascender;
		const f32 lineHeight = fontMetrics.LineHeight > 0.001f
		                           ? fontMetrics.LineHeight
		                           : m_CurrentFont.GetPointSize() * 1.2f;  // fallback if face not found

		// --- Pass 1: collect codepoints and build lines ---

		struct FTextLine
		{
			int startIndex;
			int endIndex;
			f32 width;
		};

		TArray<char32_t> codepoints;
		for (char32_t cp : text.Codepoints())
			codepoints.Add(cp);

		TArray<FTextLine> lines;

		int i = 0;
		const int n = (int)codepoints.Size();

		while (i < n)
		{
			const int lineStart  = i;
			f32       lineWidth  = 0.0f;
			int       lastSpaceIdx   = -1;
			f32       lastSpaceWidth = 0.0f;
			bool      broke = false;

			while (i < n)
			{
				const char32_t cp = codepoints[i];

				// Explicit newline always breaks
				if (cp == U'\n')
				{
					lines.Add({ lineStart, i, lineWidth });
					i++;  // consume the newline
					broke = true;
					break;
				}

				const FGlyph glyph       = atlas->FindOrAddGlyph(m_CurrentFont, cp);
				const f32    glyphAdvance = glyph.IsValid() ? (f32)glyph.Advance * scale : 0.0f;

				// Wrap check (only if not the first char of the line — never emit an empty line)
				if (wrap != ETextWrap::None && i > lineStart && lineWidth + glyphAdvance > rectWidth)
				{
					if (wrap == ETextWrap::Word && lastSpaceIdx != -1)
					{
						// Break at the last space — don't include it in the line
						lines.Add({ lineStart, lastSpaceIdx, lastSpaceWidth });
						i = lastSpaceIdx + 1;  // skip the space
					}
					else
					{
						// Char wrap, or word wrap with no space found yet
						lines.Add({ lineStart, i, lineWidth });
					}
					broke = true;
					break;
				}

				if (cp == U' ')
				{
					lastSpaceIdx   = i;
					lastSpaceWidth = lineWidth;
				}

				lineWidth += glyphAdvance;
				i++;
			}

			// End of string — add whatever remains as the last line
			if (!broke && lineStart < n)
				lines.Add({ lineStart, n, lineWidth });
		}

		if (lines.IsEmpty())
			return;

		// --- Pass 2: render lines ---

		const f32 totalHeight = (f32)lines.Size() * lineHeight;

		f32 startY;
		switch (vAlign)
		{
		case EVAlign::Center:
			startY = rect.top + (rect.GetSize().y - totalHeight) * 0.5f + ascender;
			break;
		case EVAlign::Bottom:
			startY = rect.bottom - totalHeight + ascender;
			break;
		default:  // Top, Fill, Auto
			startY = rect.top + ascender;
			break;
		}

		const u32              color     = m_CurrentPen.GetColor().ToU32();
		const FAffineTransform transform = GetCurrentTransform();

		FUIDrawItem drawItem = {
			.shaderType        = EUIShaderType::SDFText,
			.textureIndex      = 0,
			.samplerIndex      = 0,
			.drawItemFlags     = EUIDrawItemFlags::None,
			.clipRectIndex     = GetCurrentClipIndex(),
			.gradientStartIndex = 0,
			.gradientStopCount = 0,
			.userFlags         = 0,
			.data              = {}
		};
		drawItem.data[0] = FFontAtlas::kPxRange;
		drawItem.data[1] = FFontAtlas::kAtlasSize;

		u32 drawItemIndex = m_DrawList->AddDrawItem(drawItem);

		for (int lineIdx = 0; lineIdx < (int)lines.Size(); lineIdx++)
		{
			const FTextLine& line   = lines[lineIdx];
			const f32        cursorY = startY + (f32)lineIdx * lineHeight;

			f32 cursorX;
			switch (hAlign)
			{
			case EHAlign::Center:
				cursorX = rect.left + (rectWidth - line.width) * 0.5f;
				break;
			case EHAlign::Right:
				cursorX = rect.right - line.width;
				break;
			default:  // Left, Fill, Auto
				cursorX = rect.left;
				break;
			}

			for (int j = line.startIndex; j < line.endIndex; j++)
			{
				const FGlyph glyph = atlas->FindOrAddGlyph(m_CurrentFont, codepoints[j]);
				if (!glyph.IsValid())
					continue;

				const f32 quadW  = (f32)glyph.Width   * scale;
				const f32 quadH  = (f32)glyph.Height  * scale;
				const f32 localX = cursorX + (f32)glyph.BearingX * scale;
				const f32 localY = cursorY - (f32)glyph.BearingY * scale;

				if (!IsRectClipped(FRect::FromSize(localX, localY, quadW, quadH)))
				{
					const f32 u0 = (f32)glyph.X                  / (f32)glyph.AtlasSize;
					const f32 v0 = (f32)glyph.Y                  / (f32)glyph.AtlasSize;
					const f32 u1 = (f32)(glyph.X + glyph.Width)  / (f32)glyph.AtlasSize;
					const f32 v1 = (f32)(glyph.Y + glyph.Height) / (f32)glyph.AtlasSize;

					if (drawItem.textureIndex != glyph.AtlasLayerIndex)
					{
						drawItem.textureIndex = glyph.AtlasLayerIndex;
						drawItemIndex = m_DrawList->AddDrawItem(drawItem);
					}

					const FVec2 tl = transform.TransformPoint(FVec2(localX,         localY));
					const FVec2 tr = transform.TransformPoint(FVec2(localX + quadW,  localY));
					const FVec2 br = transform.TransformPoint(FVec2(localX + quadW,  localY + quadH));
					const FVec2 bl = transform.TransformPoint(FVec2(localX,          localY + quadH));

					m_DrawList->AddQuadPoints(tl, tr, br, bl, FVec2(u0, v0), FVec2(u1, v1), color, drawItemIndex);
				}

				cursorX += (f32)glyph.Advance * scale;
			}
		}
	}

} // namespace Fusion
