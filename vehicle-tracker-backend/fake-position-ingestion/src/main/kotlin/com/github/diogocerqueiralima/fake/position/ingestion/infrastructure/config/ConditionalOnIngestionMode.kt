package com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.config

import com.github.diogocerqueiralima.fake.position.ingestion.domain.model.IngestionMode
import org.springframework.context.annotation.Condition
import org.springframework.context.annotation.ConditionContext
import org.springframework.context.annotation.Conditional
import org.springframework.core.env.getProperty
import org.springframework.core.type.AnnotatedTypeMetadata

/**
 * Only creates the annotated beans when the application runs in the given ingestion mode.
 *
 * @property value the required ingestion mode
 */
@Target(AnnotationTarget.CLASS, AnnotationTarget.FUNCTION)
@Retention(AnnotationRetention.RUNTIME)
@Conditional(OnIngestionModeCondition::class)
annotation class ConditionalOnIngestionMode(val value: IngestionMode)

/**
 * The condition behind [ConditionalOnIngestionMode]. It compares the [INGESTION_MODE_PROPERTY] property with the
 * required mode. The mode is [IngestionMode.REPLAY] when the property is not set.
 */
class OnIngestionModeCondition : Condition {

    companion object {
        const val INGESTION_MODE_PROPERTY = "ingestion.mode"
    }

    override fun matches(context: ConditionContext, metadata: AnnotatedTypeMetadata): Boolean {

        val required = metadata.annotations
            .get(ConditionalOnIngestionMode::class.java)
            .getEnum("value", IngestionMode::class.java)

        val current = context.environment
            .getProperty<IngestionMode>(INGESTION_MODE_PROPERTY, IngestionMode.REPLAY)

        return required == current
    }

}
