package dev.tr7zw.firstperson.mixins;

//? if >= 1.21.9 {

import net.minecraft.client.*;
import net.minecraft.client.model.*;
import net.minecraft.client.renderer.entity.*;
import net.minecraft.client.renderer.entity.layers.*;
import net.minecraft.world.entity.*;
import org.spongepowered.asm.mixin.*;

// lower prio to run before fabric api
@SuppressWarnings("rawtypes")
@Mixin(value = HumanoidArmorLayer.class, priority = 100)
public abstract class ArmorFeatureRendererMixin<T extends LivingEntity, M extends HumanoidModel, A extends HumanoidModel>
        extends RenderLayer {

    private static Minecraft fpmMcInstance = Minecraft.getInstance();
    private static boolean hideLeftArm = false;
    private static boolean hideRightArm = false;

    protected ArmorFeatureRendererMixin(RenderLayerParent context) {
        super(context);
    }

}
//? } else {
/*import dev.tr7zw.firstperson.FirstPersonModelCore;
import dev.tr7zw.firstperson.versionless.mixinbase.ModelPartBase;
import net.minecraft.client.Minecraft;
import net.minecraft.client.model.HumanoidModel;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.client.renderer.entity.RenderLayerParent;
import net.minecraft.client.renderer.entity.layers.HumanoidArmorLayer;
import net.minecraft.client.renderer.entity.layers.RenderLayer;
import net.minecraft.world.entity.EquipmentSlot;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.item.Items;
//? if >= 1.21.3
import net.minecraft.world.item.equipment.Equippable;
import org.spongepowered.asm.mixin.*;
import org.spongepowered.asm.mixin.injection.*;
import org.spongepowered.asm.mixin.injection.callback.*;

// lower prio to run before fabric api
@SuppressWarnings("rawtypes")
@Mixin(value = HumanoidArmorLayer.class, priority = 100)
public abstract class ArmorFeatureRendererMixin<T extends LivingEntity, M extends HumanoidModel, A extends HumanoidModel>
        extends RenderLayer {

    private static Minecraft fpmMcInstance = Minecraft.getInstance();
    private static boolean hideLeftArm = false;
    private static boolean hideRightArm = false;

    protected ArmorFeatureRendererMixin(RenderLayerParent context) {
        super(context);
    }

    //? if >= 1.21.3 {

    @Inject(method = "Lnet/minecraft/client/renderer/entity/layers/HumanoidArmorLayer;shouldRender(Lnet/minecraft/world/item/equipment/Equippable;Lnet/minecraft/world/entity/EquipmentSlot;)Z", at = @At("HEAD"), cancellable = true)
    private static void shouldRender(Equippable equippable, EquipmentSlot equipmentSlot,
            CallbackInfoReturnable<Boolean> ci) {
        hideLeftArm = false;
        hideRightArm = false;
        if (FirstPersonModelCore.instance.isRenderingPlayer()) {
            if (equipmentSlot == EquipmentSlot.HEAD) {
                ci.setReturnValue(false);
            }
            if (equipmentSlot == EquipmentSlot.CHEST) {
                if (FirstPersonModelCore.instance.getLogicHandler().isSwimming(Minecraft.getInstance().player)) {
                    ci.setReturnValue(false);
                }
                if (FirstPersonModelCore.instance.getLogicHandler().hideArmsAndItems()) {
                    hideLeftArm = true;
                    hideRightArm = true;
                } else if (FirstPersonModelCore.instance.getLogicHandler().dynamicHandsEnabled()
                        && !FirstPersonModelCore.instance.getLogicHandler().lookingDown()) {// TODO DYNAMIC HAND
                    LocalPlayer player = Minecraft.getInstance().player;

                    if (!player.getOffhandItem().isEmpty()
                            || player.getMainHandItem().getItem() == Items.FILLED_MAP)
                        hideLeftArm = true;
                    if (!player.getMainHandItem().isEmpty())
                        hideRightArm = true;
                }
            }
        }
    }

    @Inject(method = "setPartVisibility", at = @At("TAIL"))
    protected void setPartVisibility(A model, EquipmentSlot slot, CallbackInfo ci) {
        if (slot != EquipmentSlot.CHEST) {
            return;
        }
        if (hideLeftArm) {
            ((ModelPartBase) (Object) model.leftArm).setHidden();
        } else {
            ((ModelPartBase) (Object) model.leftArm).showAgain();
        }
        if (hideRightArm) {
            ((ModelPartBase) (Object) model.rightArm).setHidden();
        } else {
            ((ModelPartBase) (Object) model.rightArm).showAgain();
        }
    }

    //? } else {
    /^
    @Inject(method = "setPartVisibility", at = @At("HEAD"))
    protected void resetPartVisibility(A model, EquipmentSlot slot, CallbackInfo ci) {
        ((ModelPartBase) (Object) model.head).showAgain();
        ((ModelPartBase) (Object) model.hat).showAgain();
        ((ModelPartBase) (Object) model.body).showAgain();
        ((ModelPartBase) (Object) model.leftArm).showAgain();
        ((ModelPartBase) (Object) model.rightArm).showAgain();
        ((ModelPartBase) (Object) model.leftLeg).showAgain();
        ((ModelPartBase) (Object) model.rightLeg).showAgain();
    }

    @Inject(method = "setPartVisibility", at = @At("TAIL"))
    protected void setPartVisibility(A model, EquipmentSlot slot, CallbackInfo ci) {
        if (!FirstPersonModelCore.instance.isRenderingPlayer()) {
            return;
        }
        LocalPlayer player = Minecraft.getInstance().player;
        if (player == null) {
            return;
        }
        if (slot == EquipmentSlot.HEAD) {
            ((ModelPartBase) (Object) model.head).setHidden();
            ((ModelPartBase) (Object) model.hat).setHidden();
        } else if (slot == EquipmentSlot.CHEST) {
            if (FirstPersonModelCore.instance.getLogicHandler().isSwimming(player)) {
                ((ModelPartBase) (Object) model.body).setHidden();
                ((ModelPartBase) (Object) model.leftArm).setHidden();
                ((ModelPartBase) (Object) model.rightArm).setHidden();
            } else if (FirstPersonModelCore.instance.getLogicHandler().hideArmsAndItems()) {
                ((ModelPartBase) (Object) model.leftArm).setHidden();
                ((ModelPartBase) (Object) model.rightArm).setHidden();
            } else if (FirstPersonModelCore.instance.getLogicHandler().dynamicHandsEnabled()
                    && !FirstPersonModelCore.instance.getLogicHandler().lookingDown()) {// TODO DYNAMIC HAND
                if (!player.getOffhandItem().isEmpty()
                        || player.getMainHandItem().getItem() == Items.FILLED_MAP)
                    ((ModelPartBase) (Object) model.leftArm).setHidden();
                if (!player.getMainHandItem().isEmpty())
                    ((ModelPartBase) (Object) model.rightArm).setHidden();
            }
        }
    }
    ^///? }
}
*///? }
